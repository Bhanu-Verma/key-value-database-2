#ifndef DB_EXCEPTION_HPP
#define DB_EXCEPTION_HPP

#include <exception>
#include <string>

namespace Database {
    class DBException : std::exception {
        std::string m_errorString;
    public:
        explicit DBException ( std::string_view errorString ) 
        : m_errorString { errorString } {}

        const char* what() const noexcept override {
            return m_errorString.c_str();
        }
    };
};

#endif