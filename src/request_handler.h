#pragma once
#include "http_server.h"
#include "static_files.h"
#include "game/game_service.h"
#include <boost/algorithm/string.hpp>
#include <boost/json.hpp>

#include <optional>

#include <boost/url.hpp>
#include "logger.h"

#include <variant>

#include <cassert>

namespace http_handler {
namespace beast = boost::beast;
namespace http = beast::http;
namespace sys = boost::system;
namespace json = boost::json;
using tcp = boost::asio::ip::tcp;

using namespace std::literals;

// Ответ, тело которого представлено в виде строки
using StringResponse = http::response<http::string_body>;
using FileResponse = http::response<http::file_body>;

// Вспомогательная структура для пути запроса
class ParsedPath {
public:
    explicit ParsedPath(std::string_view path);
    bool IsApi() const
    {
        return is_api_;
    }

    size_t SegmentsQty(void) const 
    {
        return segments_.size();
    }

    const std::vector<std::string> &GetSegments(void) const
    {
        return segments_;
    }

    const std::string &GetPath(void) const;

private:
    std::string allPath_;
    std::vector<std::string> segments_;
    bool is_api_ = false;
};

class Response
{
public:
    using Variant = std::variant<StringResponse, FileResponse>;

    Response() = delete;

    explicit Response(StringResponse&& r)
        : response_(std::move(r)) {}

    explicit Response(FileResponse&& r)
        : response_(std::move(r)) {}

    struct ContentType
    {
        ContentType() = delete;
        constexpr static std::string_view TEXT_CSS      = "text/css"sv;
        constexpr static std::string_view TEXT_JAVA     = "text/javascript"sv;
        constexpr static std::string_view TEXT_PLAIN    = "text/plain"sv;
        constexpr static std::string_view TEXT_HTML     = "text/html"sv;
        constexpr static std::string_view TEXT_JSON     = "application/json"sv;
        constexpr static std::string_view TEXT_XML      = "application/xml"sv;
        constexpr static std::string_view IMAGE_PNG     = "image/png"sv;
        constexpr static std::string_view IMAGE_JPEG    = "image/jpeg"sv;
        constexpr static std::string_view IMAGE_GIF     = "image/gif"sv;
        constexpr static std::string_view IMAGE_BMP     = "image/bmp"sv;
        constexpr static std::string_view IMAGE_ICO     = "image/vnd.microsoft.icon"sv;
        constexpr static std::string_view IMAGE_TIFF    = "image/tiff"sv;
        constexpr static std::string_view IMAGE_SVG     = "image/svg+xml"sv;
        constexpr static std::string_view AUDIO         = "audio/mpeg"sv;
        constexpr static std::string_view LOAD          = "application/octet-stream"sv;
        constexpr static std::string_view WEB_MANIFEST  = "application/manifest+json"sv;
        // При необходимости внутрь ContentType можно добавить и другие типы контента

        static std::string_view GetMimeType(const std::filesystem::path &file);
    };
    
    static Response make_string(
        http::status status,
        std::string_view body,
        unsigned http_version,
        bool keep_alive,
        std::string_view content_type,
        bool cache_control);

    static Response make_file(http::status status,
                        http::file_body::value_type body,
                        unsigned http_version,
                        bool keep_alive,
                        std::string_view content_type);
    
    template <typename Request>
    static Response MakeJsonResponse(
        http::status status,
        const json::value& value,
        const Request& req,
        bool cache_control = true)
    {
        return Response::make_string(
            status,
            json::serialize(value),
            req.version(),
            req.keep_alive(),
            ContentType::TEXT_JSON,
            cache_control);
    }

    template <typename Request>
    static Response MakeErrorResponse(
        http::status status,
        std::string_view code,
        std::string_view message,
        const Request& req,
        std::string_view content_type = ContentType::TEXT_JSON,
        bool cache_control = true)
    {
        return Response::make_string(
            status,
            json::serialize(MakeErrorJson(code, message)),
            req.version(),
            req.keep_alive(),
            content_type,
            cache_control);
    }

    template <typename Request>
    static Response MakeMethodNotAllowed(
    const Request& req,
    std::string_view allowed_method)
    {
        StringResponse res{http::status::method_not_allowed, req.version()};
        
        // Заголовки
        res.set(http::field::allow, std::string(allowed_method));
        res.set(http::field::content_type, "application/json");
        res.set(http::field::cache_control, "no-cache");
        
        // Тело
        json::value body = {
            {"code", "invalidMethod"},
            {"message", "Only POST method is expected"}
        };
        
        res.body() = json::serialize(body);
        res.content_length(res.body().size());
        res.keep_alive(req.keep_alive());
        
        return Response(std::move(res));
    }

    Variant &Get()
    {
        return response_;
    }

private:
    Variant response_;
    explicit Response(Variant &&resp): response_(std::move(resp)){};

    // Формирование JSON ошибки
    static json::value MakeErrorJson(std::string_view code, std::string_view message);
};

class ApiHandler {
public:
    using respStatus = http::status;
    ApiHandler(game::GameService &game_service): game_service_{game_service}{};

    Response HandlerRequest(
        const ParsedPath &parsed_path,
        const http::request<http::string_body> &req);

private:
    template <typename Fn>
    Response ExecuteAuthorization(
        const http::request<http::string_body> &req,
        Fn &&action)
    {
        if (auto res = GetAuthorizationToken(req))
        {
            return action(req, *res);
        }
        return Response::MakeErrorResponse(
            respStatus::unauthorized,
            "invalidToken",
            "Authorization header is missing",
            req);
    }

    std::optional<Response> HandlerGetReq(
        const ParsedPath &parsed_path,
        const http::request<http::string_body> &req);
    std::optional<Response> HandlerPostReq(
        const ParsedPath &parsed_path,
        const http::request<http::string_body> &req);

    std::optional<const std::string> GetAuthorizationToken(const http::request<http::string_body> &req);

    game::GameService &game_service_;
};

class StaticFilesHandler {
public:
    explicit StaticFilesHandler(static_files::StaticFiles &files) : files_{files}
    {}

    Response HandlerRequest(
        const ParsedPath &parsed_path,
        const http::request<http::string_body> &req
    )
    {
        using respStatus = http::status;

        Response resp = [&]() -> Response
        {
            if (auto method = req.method(); method != http::verb::get && method != http::verb::head)
            {
                return Response::MakeErrorResponse(
                    respStatus::not_found,
                    "badRequest",
                    "Method not allowed",
                    req
                );
            }
            // файлы
            std::filesystem::path path = files_.GetDir();

            if (!parsed_path.GetPath().empty())
            {
                path.append(parsed_path.GetPath());
            }
            else
            {
                path.append(files_.GetIndexFile());
            }

            // Не принадлежит основной директории
            if (!files_.IsSubPath(path))
            {
                return Response::MakeErrorResponse(
                    respStatus::bad_request,
                    "badRequest",
                    "Invalid file path",
                    req,
                    Response::ContentType::TEXT_PLAIN
                );
            }

            if (!files_.FileExist(path))
            {
                return Response::MakeErrorResponse(
                    respStatus::not_found,
                    "FileNotFound",
                    "File not found",
                    req,
                    Response::ContentType::TEXT_PLAIN
                );
            }

            http::file_body::value_type file;
            if (sys::error_code ec; file.open(path.string().c_str(), beast::file_mode::read, ec), ec) 
            {
                return Response::MakeErrorResponse(
                    respStatus::internal_server_error,
                    "FileOpenError",
                    "Failed to open file",
                    req
                );
            }

            return Response::make_file(
                respStatus::ok,
                std::move(file),
                req.version(),
                req.keep_alive(),
                Response::ContentType::GetMimeType(path)
            );
        }();
        return resp;
    }

private:
    static_files::StaticFiles &files_;
};


class RequestHandler : public std::enable_shared_from_this<RequestHandler> {
public:
    using Strand = boost::asio::strand<boost::asio::io_context::executor_type>;

    explicit RequestHandler(game::GameService &game_service, static_files::StaticFiles &files, Strand api_strand)
        : api_handler_(game_service),
          files_handler_(files),
          api_strand_{api_strand}
          {}

    RequestHandler(const RequestHandler&) = delete;
    RequestHandler& operator=(const RequestHandler&) = delete;

    template <typename Body, typename Allocator, typename Send>
    void operator()(http::request<Body, http::basic_fields<Allocator>>&& req, tcp::socket &, Send&& send);

private:
    ApiHandler api_handler_;
    StaticFilesHandler files_handler_;
    Strand api_strand_;
};

template <typename Body, typename Allocator, typename Send>
inline void RequestHandler::operator()(http::request<Body, http::basic_fields<Allocator>> &&req, tcp::socket &, Send &&send)
{
    // Обработать запрос request и отправить ответ, используя send
    using respStatus = http::status;
    
    auto decoded = boost::urls::decode_view(req.target());
    std::string decoded_str(decoded.begin(), decoded.end()); // конвертируем в std::string
    ParsedPath parsed_path{decoded_str}; // передаем std::string

    if (parsed_path.IsApi())
    {
        auto handle = [
            self = shared_from_this(),
            send = std::move(send),
            req = std::move(req),
            parsed_path = std::move(parsed_path)
        ]() mutable
        {
            // Проверяем, что мы действительно внутри strand
            assert(self->api_strand_.running_in_this_thread());

            auto resp = self->api_handler_.HandlerRequest(parsed_path, req);

            std::visit(
            [&](auto &res)
            {
                send(std::move(res));
            },
            resp.Get());

        };
        boost::asio::dispatch(api_strand_, handle);
    }
    else
    {
        Response resp = files_handler_.HandlerRequest(parsed_path, req);
        std::visit(
            [&](auto &res)
            {
                send(std::move(res));
            },
            resp.Get());
    }
}

/**
 * Класс декоратор
 */
template <typename Handler>
class LoggingRequestHandler
{
public:
    explicit LoggingRequestHandler(std::shared_ptr<Handler> &handler) : handler_{handler}{}

    template <typename Body, typename Allocator, typename Send>
    void operator()(http::request<Body, http::basic_fields<Allocator>> &&req, tcp::socket &socket, Send &&send)
    {
        LogRequest(req, socket);

        auto start = std::chrono::steady_clock::now();

        (*handler_)(std::move(req), socket, [send = std::move(send), start](auto&& response) mutable 
        {
            auto end = std::chrono::steady_clock::now();
            LogResponse(response,
                        static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()));

            send(std::forward<decltype(response)>(response));
        });
    }
private:
    std::shared_ptr<Handler> &handler_;

    static void LogRequest(const auto& req, tcp::socket &socket)
    {
        
        json::value data{
            {"ip", socket.remote_endpoint().address().to_string()},
            {"URI", std::string(req.target())},
            {"method", std::string(http::to_string(req.method()))}
        };

        Logger::GetInstance().Log(data, "request received");
    }

    static void LogResponse(const auto& resp, int response_time)
    {
        auto it = resp.find(http::field::content_type);
        json::value data{
            {"code", resp.result_int()},
            {"response_time", response_time},
            {"content_type", std::string(it->value())}
        };

        Logger::GetInstance().Log(data, "response sent");
    }

};

} // namespace http_handler
