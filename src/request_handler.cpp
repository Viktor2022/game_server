#include "request_handler.h"
#include <unordered_map>
#include <json_utils.h>
#include <global_settings.h>

namespace http_handler {

ParsedPath::ParsedPath(std::string_view path)
{ 
    // Убираем ведущий слеш и разбиваем на сегменты
    if (path.empty() || path[0] != '/') {
        return;
    }
    
    path.remove_prefix(1); // убираем первый '/'

    allPath_ = path;
    
    if (path.empty()) {
        return;
    }
    // Разбиваем на сегменты
    boost::split(segments_, path, boost::is_any_of("/"));
    
    // Проверяем, что первый сегмент - "api"
    if (!segments_.empty() && segments_[0] == "api") {
        is_api_ = true;
        // Удаляем "api" из сегментов для удобства
        segments_.erase(segments_.begin());
    }
}

const std::string &ParsedPath::GetPath(void) const
{
    return allPath_;
}



std::string_view Response::ContentType::GetMimeType(const std::filesystem::path &file)
{
    // Приводим всё к нижнему регистру для поиска
    std::string ext = file.extension().string();
    
    // Если нет расширения или точка - возвращаем application/octet-stream
    if (ext.empty() || ext == ".") {
        return LOAD;
    }
    
    // Убираем точку и приводим к нижнему регистру
    ext = ext.substr(1); // убираем точку
    std::transform(ext.begin(), ext.end(), ext.begin(), 
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    
    // Карта MIME-типов
    static const std::unordered_map<std::string, std::string_view> mimeTypes = {
        {"htm",     TEXT_HTML},
        {"html",    TEXT_HTML},
        {"css",     TEXT_CSS},
        {"txt",     TEXT_PLAIN},
        {"js",      TEXT_JAVA},
        {"json",    TEXT_JSON},
        {"xml",     TEXT_XML},
        {"png",     IMAGE_PNG},
        {"jpg",     IMAGE_JPEG},
        {"jpe",     IMAGE_JPEG},
        {"jpeg",    IMAGE_JPEG},
        {"gif",     IMAGE_GIF},
        {"bmp",     IMAGE_BMP},
        {"ico",     IMAGE_ICO},
        {"tiff",    IMAGE_TIFF},
        {"tif",     IMAGE_TIFF},
        {"svg",     IMAGE_SVG},
        {"svgz",    IMAGE_SVG},
        {"mp3",     AUDIO},
    };
    
    // Ищем в карте
    auto it = mimeTypes.find(ext);
    if (it != mimeTypes.end()) {
        return it->second;
    }
    
    // По умолчанию
    return LOAD;
}

Response Response::make_string(http::status status, std::string_view body, unsigned http_version, bool keep_alive, std::string_view content_type, bool cache_control)
{
    StringResponse res{status, http_version};
    res.set(http::field::content_type, content_type);
    if (cache_control)
    {
        res.set(http::field::cache_control, "no-cache");
    }
    res.body() = body;
    res.content_length(body.size());
    res.keep_alive(keep_alive);
    return Response(std::move(res)); 
}

Response Response::make_file(http::status status, http::file_body::value_type body, unsigned http_version, bool keep_alive, std::string_view content_type)
{
    FileResponse res{status, http_version};
    res.set(http::field::content_type, content_type);
    res.body() = std::move(body);
    // Метод prepare_payload заполняет заголовки Content-Length и Transfer-Encoding
    // в зависимости от свойств тела сообщения
    // TODO: добавил
    res.keep_alive(keep_alive);
    res.prepare_payload();
    return Response(std::move(res)); 
}

json::value Response::MakeErrorJson(std::string_view code, std::string_view message)
{
    json::object obj;
    obj["code"] = std::string(code);
    obj["message"] = std::string(message);
    return obj;
}

Response ApiHandler::HandlerRequest(const ParsedPath &parsed_path, const http::request<http::string_body> &req)
{
    Response resp = [&]() -> Response
    {
        if (auto post_resp = HandlerPostReq(parsed_path, req); post_resp.has_value())
        {
            return std::move(post_resp.value());
        }
        else if (auto get_resp = HandlerGetReq(parsed_path, req); get_resp.has_value())
        {
            return std::move(get_resp.value());
        }
        else
        {
            return Response::MakeErrorResponse(
                respStatus::bad_request,
                "badRequest",
                "Method not allowed",
                req
            );
        }

    }();
    return resp;
}

std::optional<Response> ApiHandler::HandlerGetReq(const ParsedPath &parsed_path, const http::request<http::string_body> &req)
{
    if (parsed_path.SegmentsQty() == 0 || parsed_path.GetSegments()[0] != "v1")
    {
        if (req.method() != http::verb::get && req.method() != http::verb::head)
        {
            return Response::MakeMethodNotAllowed(req, "GET, HEAD");
        }
        return Response::MakeErrorResponse(
            respStatus::bad_request,
            "badRequest",
            "Bad request",
            req
        );
    }

    if (parsed_path.SegmentsQty() == 2 && parsed_path.GetSegments()[1] == "maps")
    {
        if (req.method() != http::verb::get && req.method() != http::verb::head)
        {
            return Response::MakeMethodNotAllowed(req, "GET, HEAD");
        }
        return Response::MakeJsonResponse(
            respStatus::ok,
            game_service_.GetMaps(),
            req
        );
    }

    if (parsed_path.SegmentsQty() == 3 && parsed_path.GetSegments()[1] == "maps")
    {
        if (req.method() != http::verb::get && req.method() != http::verb::head)
        {
            return Response::MakeMethodNotAllowed(req, "GET, HEAD");
        }

        try
        {
            auto map = game_service_.GetMap(parsed_path.GetSegments()[2]);
            return Response::MakeJsonResponse(
                respStatus::ok,
                map,
                req);
        }
        catch(game::ApplicationError &ec)
        {
            return Response::MakeErrorResponse(
                respStatus::not_found,
                ec.GetErrorInfo().code,
                ec.GetErrorInfo().message,
                req);
        }
    }

    if (parsed_path.SegmentsQty() == 3 &&
        parsed_path.GetSegments()[1] == "game" &&
        parsed_path.GetSegments()[2] == "players")
    {
        if (req.method() != http::verb::get && req.method() != http::verb::head)
        {
            return Response::MakeMethodNotAllowed(req, "GET, HEAD");
        }

        return ExecuteAuthorization(req, 
        [this](const http::request<http::string_body> req, const std::string &token)
        {
            // Используем игровой интерфейс
            try
            {
                auto users = this->game_service_.GetActualPlayers(token);
                return Response::MakeJsonResponse(
                    respStatus::ok,
                    users,
                    req);
            }
            catch(game::ApplicationError &ec)
            {
                return Response::MakeErrorResponse(
                    respStatus::unauthorized,
                    ec.GetErrorInfo().code,
                    ec.GetErrorInfo().message,
                    req);
            }
        });
    }

    if (parsed_path.SegmentsQty() == 3 &&
        parsed_path.GetSegments()[1] == "game" &&
        parsed_path.GetSegments()[2] == "state")
    {
        if (req.method() != http::verb::get && req.method() != http::verb::head)
        {
            return Response::MakeMethodNotAllowed(req, "GET, HEAD");
        }

        return ExecuteAuthorization(req, 
        [this](const http::request<http::string_body> req, const std::string &token)
        {
            // Используем игровой интерфейс
            try
            {
                auto users = this->game_service_.GetGameState(token);
                return Response::MakeJsonResponse(
                    respStatus::ok,
                    users,
                    req
                    );
            }
            catch(game::ApplicationError &ec)
            {
                return Response::MakeErrorResponse(
                    respStatus::unauthorized,
                    ec.GetErrorInfo().code,
                    ec.GetErrorInfo().message,
                    req
                    );
            }
        });
    }
    if (parsed_path.SegmentsQty() == 3 &&
        parsed_path.GetSegments()[1] == "game" &&
        parsed_path.GetSegments()[2].find("records") != std::string::npos)
    {
        if (req.method() != http::verb::get && req.method() != http::verb::head)
        {
            return Response::MakeMethodNotAllowed(req, "GET, HEAD");
        }

        // Используем игровой интерфейс
        try
        {
            auto record = game_service_.GetRecord(parsed_path.GetSegments()[2]);
            return Response::MakeJsonResponse(
                respStatus::ok,
                record,
                req
                );
        }
        catch(game::ApplicationError &ec)
        {
            return Response::MakeErrorResponse(
                respStatus::bad_request,
                ec.GetErrorInfo().code,
                ec.GetErrorInfo().message,
                req
                );
        }
    }

    

    return {};
}

std::optional<Response> ApiHandler::HandlerPostReq(const ParsedPath &parsed_path, const http::request<http::string_body> &req)
{
    auto segments = parsed_path.GetSegments();
    if (segments[1] == "game" && segments[2] == "join")
    {
        if (req.method() != http::verb::post)
        {
            return Response::MakeMethodNotAllowed(req, "POST");
        }
        try
        {
            auto res = game_service_.AddPlayer(req.body());
            return Response::MakeJsonResponse(
                respStatus::ok,
                {
                    {"authToken", *res.tokenId_},
                    {"playerId", *res.userId_}
                },
                req);
        }
        catch (const game::ApplicationError &ec)
        {
            respStatus status;

            switch (ec.GetErrorCode())
            {
            case game::ApplicationError::ErrorCode::MapNotFound:
                status = respStatus::not_found;
                break;
            case game::ApplicationError::ErrorCode::UserNameEmpty:
                status = respStatus::bad_request;
                break;
            case game::ApplicationError::ErrorCode::JsonParserErr:
                status = respStatus::bad_request;
                break;
            
            default:
                assert(false);
                break;
            }

            return Response::MakeErrorResponse(
                status,
                ec.GetErrorInfo().code,
                ec.GetErrorInfo().message,
                req);
        }
    }

    if (segments[1] == "game" && segments[2] == "player" && segments[3] == "action")
    {
        if (req.method() != http::verb::post)
        {
            return Response::MakeMethodNotAllowed(req, "POST");
        }
        if (auto it = req.find(http::field::content_type); 
        it == req.end() || it->value() != "application/json")
        {
            return Response::MakeErrorResponse(
                respStatus::bad_request,
                "invalidArgument",
                "Invalid content type",
                req);
        }
        return ExecuteAuthorization(req, 
        [this](const http::request<http::string_body> &req, const std::string &token)
        {
            try
            {
                this->game_service_.PlayerAction(token, req.body());
                return Response::MakeJsonResponse(
                respStatus::ok,
                json::object{},
                req);
            }
            catch(const game::ApplicationError &ec)
            {
                respStatus status;

                switch (ec.GetErrorCode())
                {
                case game::ApplicationError::ErrorCode::Unauthorized:
                    status = respStatus::unauthorized;
                    break;
                case game::ApplicationError::ErrorCode::JsonParserErr:
                    status = respStatus::bad_request;
                    break;
                case game::ApplicationError::ErrorCode::MapNotFound:
                    status = respStatus::not_found;
                    break;
                
                default:
                    assert(false);
                    break;
                }
                return Response::MakeErrorResponse(
                    respStatus::unauthorized,
                    ec.GetErrorInfo().code,
                    ec.GetErrorInfo().message,
                    req);
            }

        });
    }

    if (segments[1] == "game" && segments[2] == "tick" && !game::global::Settings::GetInstance().TickOnServer())
    {
        if (req.method() != http::verb::post)
        {
            return Response::MakeMethodNotAllowed(req, "POST");
        }
        try
        {
            game_service_.TimeAction(req.body());
            return Response::MakeJsonResponse(
                respStatus::ok,
                json::object{},
                req);
        }
        catch (const game::ApplicationError &ec)
        {
            return Response::MakeErrorResponse(
                respStatus::bad_request,
                ec.GetErrorInfo().code,
                ec.GetErrorInfo().message,
                req);
        }

    }


    return {};
}

std::optional<const std::string> ApiHandler::GetAuthorizationToken(const http::request<http::string_body> &req)
{
    std::optional<std::string> res;
    auto it = req.find(http::field::authorization);
    if (it != req.end())
    {
        std::string bearer = "Bearer";
        std::string_view auth_header = it->value();
        if (size_t pos = auth_header.find(bearer) != std::string::npos &&
            auth_header.size() > bearer.size())
        {
            std::string token = std::move(std::string(auth_header.substr(pos + bearer.size())));
            if (token.size() == 32)
            {
                res = token;
            }
        }
    }

    return res;
}

} // namespace http_handler
