#pragma once

#include <boost/log/trivial.hpp>
#include <boost/log/utility/setup.hpp>
#include <boost/log/utility/manipulators/add_value.hpp>
#include <boost/log/expressions.hpp>
#include <boost/log/utility/setup/common_attributes.hpp>

#include <boost/json.hpp>
#include <boost/date_time/posix_time/posix_time.hpp>

#include <iostream>
#include <string_view>

namespace json = boost::json;
namespace logging = boost::log;
namespace expr = boost::log::expressions;

namespace keywords = boost::log::keywords;

using namespace std::literals;

BOOST_LOG_ATTRIBUTE_KEYWORD(additional_data, "AdditionalData", json::value)
BOOST_LOG_ATTRIBUTE_KEYWORD(timestamp, "TimeStamp", boost::posix_time::ptime)


class Logger
{
public:

    Logger(const Logger &) = delete;
    Logger(Logger &&) = delete;

    Logger &operator=(const Logger &) = delete;
    Logger &operator=(Logger &&) = delete;

    static Logger &GetInstance()
    {
        static Logger log(std::cout);
        return log;
    }

    void Log(json::value &additionData, const std::string message)
    {
        BOOST_LOG_TRIVIAL(info) << logging::add_value(additional_data, additionData) << message;
    }

private:

    Logger(std::ostream& os)
    {
        auto sink = logging::add_console_log(
            os,
            keywords::auto_flush = true
        );

        sink->set_formatter(
            [](logging::record_view const& rec,
               logging::formatting_ostream& strm)
            {
                json::object obj;

                obj["timestamp"] =
                    boost::posix_time::to_iso_extended_string(
                        rec[timestamp].get());

                if (auto data = rec[additional_data]) {
                    obj["data"] = data.get();
                } else {
                    obj["data"] = json::object{};
                }

                obj["message"] = rec[expr::smessage].get();

                strm << json::serialize(obj);
            });

        logging::add_common_attributes();
    }
};
