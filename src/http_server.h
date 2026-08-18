#pragma once
#include "sdk.h"

#include <iostream>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/strand.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>

#include "logger.h"

namespace http_server {

namespace net = boost::asio;
using tcp = net::ip::tcp;
namespace beast = boost::beast;
namespace sys = boost::system;
namespace http = beast::http;
using namespace std::literals;

// Для синхронного вывода в Boost.Asio могут использовать любой тип, удовлетворяющий требованиям,
// описанным в документе:
// https://www.boost.org/doc/libs/1_78_0/doc/html/boost_asio/reference/SyncWriteStream.html
class SyncWriteOStreamAdapter {
public:
    explicit SyncWriteOStreamAdapter(std::ostream& os)
        : os_{os} {
    }

    template <typename ConstBufferSequence>
    size_t write_some(const ConstBufferSequence& cbs, sys::error_code& ec) {
        const size_t total_size = net::buffer_size(cbs);
        if (total_size == 0) {
            ec = {};
            return 0;
        }
        size_t bytes_written = 0;
        for (const auto& cb : cbs) {
            const size_t size = cb.size();
            const char* const data = reinterpret_cast<const char*>(cb.data());
            if (size > 0) {
                if (!os_.write(reinterpret_cast<const char*>(data), size)) {
                    ec = make_error_code(boost::system::errc::io_error);
                    return bytes_written;
                }
                bytes_written += size;
            }
        }
        ec = {};
        return bytes_written;
    }

    template <typename ConstBufferSequence>
    size_t write_some(const ConstBufferSequence& cbs) {
        sys::error_code ec;
        const size_t bytes_written = write_some(cbs, ec);
        if (ec) {
            throw std::runtime_error("Failed to write");
        }
        return bytes_written;
    }

private:
    std::ostream& os_;
};



static void ReportError(beast::error_code ec, std::string_view what) {
    Logger &log = Logger::GetInstance();
    json::value report = {
        {"code", ec.value()},
        {"text", ec.message()},
        {"where", what}
    };
    log.Log(report, "error");
}

class SessionBase {
public:
    SessionBase(SessionBase &) = delete;
    SessionBase &operator=(const SessionBase &) = delete;

    void Run();

protected:
    using HttpRequest = http::request<http::string_body>;
    explicit SessionBase(tcp::socket &&socket) : stream_(std::move(socket))
    {}

    ~SessionBase() = default;

    template <typename Body, typename Field>
    void Write(http::response<Body, Field>&& response)
    {
        // Запись выполняется асинхронно, поэтому response перемещаем в область кучи
        auto save_response = std::make_shared<http::response<Body, Field>>(std::move(response));
        auto self = GetSharedThis();

        http::async_write(stream_, *save_response, [save_response, self](beast::error_code ec, std::size_t bytes_written)
        {
            self->OnWrite(save_response->need_eof(), ec, bytes_written);
        });
    }

    tcp::socket &GetSocket(void)
    {
        return stream_.socket();
    }

private:
    beast::tcp_stream stream_;
    beast::flat_buffer buf_;
    HttpRequest request_;

    void OnWrite(bool close, beast::error_code ec, [[maybe_unused]] std::size_t bytes_written);

    void Read();

    /**
     * В OnRead возможны три ситуации:
     * > Если клиент закрыл соединение, то сервер должен завершить сеанс.
     * > Если произошла ошибка чтения, выведите её в stdout.
     * > Если запрос прочитан без ошибок, делегируйте его обработку классу-наследнику.
     */
    void OnRead(beast::error_code ec, [[maybe_unused]] std::size_t bytes_read);    

    void Close();
    
    virtual std::shared_ptr<SessionBase> GetSharedThis() = 0;

    // Обработку запроса делегируем подклассу
    virtual void HandleRequest(HttpRequest&& request) = 0;

};

template <typename RequestHandler>
class Session : public SessionBase, public std::enable_shared_from_this<Session<RequestHandler>> {
public:
    template <typename Handler>
    explicit Session(tcp::socket &&socket, Handler &&request_handler):
        SessionBase(std::move(socket)),
        request_handler_(std::forward<Handler>(request_handler))
    {}

private:
    RequestHandler request_handler_;

    std::shared_ptr<SessionBase> GetSharedThis() override
    {
        return this->shared_from_this();
    }

    void HandleRequest(HttpRequest&& request) override
    {
        // Захватываем умный указатель на текущий объект Session в лямбде,
        // чтобы продлить время жизни сессии до вызова лямбды.
        // Используется generic-лямбда функция, способная принять response произвольного типа
        request_handler_(std::move(request), GetSocket(), [self = this->shared_from_this()](auto&& response)
        {
            self->Write(std::move(response));
        });
    }

};

template <typename RequestHandler>
class Listener : public std::enable_shared_from_this<Listener<RequestHandler>> {
public:
    template <typename Handler>
    Listener(net::io_context& ioc, const tcp::endpoint& endpoint, Handler&& request_handler)
        : ioc_(ioc)
        // Обработчики асинхронных операций acceptor_ будут вызываться в своём strand
        , acceptor_(net::make_strand(ioc))
        , request_handler_(std::forward<Handler>(request_handler)) {
        // Открываем acceptor, используя протокол (IPv4 или IPv6), указанный в endpoint
        acceptor_.open(endpoint.protocol());

        // После закрытия TCP-соединения сокет некоторое время может считаться занятым,
        // чтобы компьютеры могли обменяться завершающими пакетами данных.
        // Однако это может помешать повторно открыть сокет в полузакрытом состоянии.
        // Флаг reuse_address разрешает открыть сокет, когда он "наполовину закрыт"
        acceptor_.set_option(net::socket_base::reuse_address(true));
        // Привязываем acceptor к адресу и порту endpoint
        acceptor_.bind(endpoint);
        // Переводим acceptor в состояние, в котором он способен принимать новые соединения
        // Благодаря этому новые подключения будут помещаться в очередь ожидающих соединений
        acceptor_.listen(net::socket_base::max_listen_connections);
    }

    void Run()
    {
        DoAccept();
    }

private:
    net::io_context& ioc_;
    tcp::acceptor acceptor_;
    RequestHandler request_handler_;

    void AsyncRunSession(tcp::socket &&socket)
    {
        std::make_shared<Session<RequestHandler>>(std::move(socket), request_handler_)->Run();
    }

    void DoAccept() {
        acceptor_.async_accept(
            // Передаём последовательный исполнитель, в котором будут вызываться обработчики
            // асинхронных операций сокета
            net::make_strand(ioc_),
            // С помощью bind_front_handler создаём обработчик, привязанный к методу OnAccept
            // текущего объекта.
            // Так как Listener — шаблонный класс, нужно подсказать компилятору, что
            // shared_from_this — метод класса, а не свободная функция.
            // Для этого вызываем его, используя this
            // Этот вызов bind_front_handler аналогичен
            // namespace ph = std::placeholders;
            // std::bind(&Listener::OnAccept, this->shared_from_this(), ph::_1, ph::_2)
            beast::bind_front_handler(&Listener::OnAccept, this->shared_from_this()));
    }

    // Метод socket::async_accept создаст сокет и передаст его в OnAccept
    void OnAccept(beast::error_code ec, tcp::socket socket) {
        using namespace std::literals;

        if (ec) {
            return ReportError(ec, "accept"sv);
        }

        // Асинхронно обрабатываем сессию
        AsyncRunSession(std::move(socket));

        // Принимаем новое соединение
        DoAccept();
    }
};

template <typename RequestHandler>
void ServeHttp(net::io_context& ioc, const tcp::endpoint& endpoint, RequestHandler&& handler) {
    // При помощи decay_t исключим ссылки из типа RequestHandler,
    // чтобы Listener хранил RequestHandler по значению
    using MyListener = Listener<std::decay_t<RequestHandler>>;
    std::make_shared<MyListener>(ioc, endpoint, std::forward<RequestHandler>(handler))->Run(); 
}


}  // namespace http_server
