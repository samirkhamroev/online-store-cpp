cmake_minimum_required(VERSION 3.15)
project(OnlineStoreCpp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Находим установленные через vcpkg библиотеки
find_package(Crow REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(jwt-cpp REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(SQLite3 REQUIRED)

# Добавляем исполняемый файл
add_executable(OnlineStoreCpp
    src/main.cpp
    src/auth.cpp
    src/auth.h
    src/products.cpp
    src/products.h
    src/users.cpp
    src/users.h
    src/middleware.cpp
    src/middleware.h
    src/database.cpp
    src/database.h
)

# Линкуем библиотеки
target_link_libraries(OnlineStoreCpp
    PRIVATE
    Crow::Crow
    nlohmann_json::nlohmann_json
    jwt-cpp::jwt-cpp
    OpenSSL::SSL
    OpenSSL::Crypto
    SQLite::SQLite3
)

# Указываем пути к заголовочным файлам
target_include_directories(OnlineStoreCpp PRIVATE src)