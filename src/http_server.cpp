#include "http_server.h"

namespace http_server {

void SessionBase::Run()
{
    // Вызываем метод Read, используя executor объекта stream_.
    // Таким образом вся работа со stream_ будет выполняться, используя его executor
    net::dispatch(stream_.get_executor(),
                beast::bind_front_handler(&SessionBase::Read, GetSharedThis()));
}
void SessionBase::OnWrite(bool close, beast::error_code ec, [[maybe_unused]] std::size_t bytes_written)
{
    if (ec)
    {
        return ReportError(ec, "write"sv);
    }
    if (close)
    {
        return Close();
    }
    // Считываем следующий запрос
    Read();
}
void SessionBase::Read()
{
    request_ = {};
    // Очищаем запрос от прежнего значения (метод Read может быть вызван несколько раз)
    stream_.expires_after(30s);
    // Считываем request_ из stream_, используя buffer_ для хранения считанных данных
    http::async_read(stream_, buf_, request_, beast::bind_front_handler(&SessionBase::OnRead, GetSharedThis()));
}
void SessionBase::OnRead(beast::error_code ec, [[maybe_unused]] std::size_t bytes_read)
{
    if (ec == http::error::end_of_stream)
    {
        return Close();
    }

    if (ec)
    {
        return ReportError(ec, "read"sv);
    }

    HandleRequest(std::move(request_));
}
void SessionBase::Close()
{
    beast::error_code ec;
    stream_.socket().shutdown(tcp::socket::shutdown_send, ec);
    if (ec)
    {
        return ReportError(ec, "close"sv);
    }
}
} // namespace http_server
