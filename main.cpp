#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#endif

#include <iostream>
#include <string>
#include <sstream>
#include <cstring>
#include <map>
#include <vector>
#include <ctime>
#include <iomanip>

using namespace std;

string generateId() {
    static int counter = 1;
    return to_string(counter++);
}

string getCurrentTime() {
    time_t now = time(0);
    tm* ltm = localtime(&now);
    stringstream ss;
    ss << 1900 + ltm->tm_year << "-"
       << setw(2) << setfill('0') << 1 + ltm->tm_mon << "-"
       << setw(2) << setfill('0') << ltm->tm_mday << " "
       << setw(2) << setfill('0') << ltm->tm_hour << ":"
       << setw(2) << setfill('0') << ltm->tm_min << ":"
       << setw(2) << setfill('0') << ltm->tm_sec;
    return ss.str();
}

string hashPassword(const string& password) {
    string hash = "hashed_";
    for (char c : password) {
        hash += to_string((int)c + 10);
    }
    return hash;
}

bool verifyPassword(const string& password, const string& hash) {
    return hashPassword(password) == hash;
}

struct User {
    string id;
    string email;
    string first_name;
    string last_name;
    string password_hash;
    string role;
};

struct Product {
    string id;
    string title;
    string category;
    string description;
    double price;
};

vector<User> users;
vector<Product> products;
map<string, string> refreshTokens;
map<string, string> accessTokens;

void initData() {
    User admin = {"1", "admin@test.com", "Admin", "Admin", hashPassword("admin123"), "admin"};
    User seller = {"2", "seller@test.com", "Seller", "Seller", hashPassword("seller123"), "seller"};
    User user = {"3", "user@test.com", "User", "User", hashPassword("user123"), "user"};
    users.push_back(admin);
    users.push_back(seller);
    users.push_back(user);

    products.push_back({"1", "Игровой ноутбук", "Электроника", "Мощный игровой ноутбук с RTX 4060, 16GB RAM", 129999.99});
    products.push_back({"2", "Беспроводная мышь", "Электроника", "Logitech G Pro X Superlight, 25K DPI", 8999.99});
    products.push_back({"3", "Механическая клавиатура", "Электроника", "Keychron K2, Hot-swappable, RGB", 6999.99});
    products.push_back({"4", "Монитор 27\"", "Электроника", "4K IPS монитор для дизайнеров, HDR400", 45999.99});
    products.push_back({"5", "Наушники", "Аудио", "Беспроводные наушники с шумоподавлением", 14999.99});
    products.push_back({"6", "Смартфон", "Мобильные устройства", "Флагманский смартфон с отличной камерой", 79999.99});
    products.push_back({"7", "Планшет", "Мобильные устройства", "Для работы и учёбы, с поддержкой стилуса", 45999.99});
    products.push_back({"8", "Внешний SSD", "Хранение данных", "1TB внешний накопитель, USB-C, 1000MB/s", 12999.99});
    products.push_back({"9", "Веб-камера", "Аксессуары", "4K для стримов и конференций, автофокус", 8999.99});
    products.push_back({"10", "Микрофон", "Аудио", "Конденсаторный микрофон для подкастов", 5999.99});
}

string generateAccessToken(const string& userId) {
    string token = "access_" + userId + "_" + getCurrentTime();
    accessTokens[token] = userId;
    return token;
}

string generateRefreshToken(const string& userId) {
    string token = "refresh_" + userId + "_" + getCurrentTime();
    refreshTokens[token] = userId;
    return token;
}

bool verifyAccessToken(const string& token, string& userId) {
    if (accessTokens.find(token) != accessTokens.end()) {
        userId = accessTokens[token];
        return true;
    }
    return false;
}

bool verifyRefreshToken(const string& token, string& userId) {
    if (refreshTokens.find(token) != refreshTokens.end()) {
        userId = refreshTokens[token];
        return true;
    }
    return false;
}

void sendResponse(int clientSocket, const string& content, const string& contentType = "application/json", int statusCode = 200) {
    string statusText = (statusCode == 200) ? "OK" : (statusCode == 201) ? "Created" : (statusCode == 400) ? "Bad Request" : (statusCode == 401) ? "Unauthorized" : (statusCode == 403) ? "Forbidden" : (statusCode == 404) ? "Not Found" : "Internal Server Error";
    ostringstream response;
    response << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n"
             << "Content-Type: " << contentType << "\r\n"
             << "Content-Length: " << content.length() << "\r\n"
             << "Connection: close\r\n"
             << "\r\n"
             << content;
    string responseStr = response.str();
#ifdef _WIN32
    send(clientSocket, responseStr.c_str(), responseStr.length(), 0);
    closesocket(clientSocket);
#else
    send(clientSocket, responseStr.c_str(), responseStr.length(), 0);
    close(clientSocket);
#endif
}

void sendJsonResponse(int clientSocket, const string& json, int statusCode = 200) {
    sendResponse(clientSocket, json, "application/json", statusCode);
}

void sendError(int clientSocket, const string& message, int statusCode) {
    sendJsonResponse(clientSocket, "{\"error\":\"" + message + "\"}", statusCode);
}

string getMainPage() {
    return R"(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <title>🛍️ Интернет-магазин на C++</title>
    <style>
        * { margin: 0; padding: 0; box-sizing: border-box; }
        body { font-family: 'Segoe UI', sans-serif; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); min-height: 100vh; padding: 20px; }
        .container { max-width: 1400px; margin: 0 auto; }
        header { text-align: center; margin-bottom: 40px; color: white; }
        header h1 { font-size: 2.5em; margin-bottom: 10px; text-shadow: 2px 2px 4px rgba(0,0,0,0.3); }
        .filters { background: white; padding: 20px; border-radius: 15px; margin-bottom: 30px; display: flex; gap: 15px; flex-wrap: wrap; }
        .search { flex: 1; min-width: 200px; }
        .search input { width: 100%; padding: 12px; border: 2px solid #e0e0e0; border-radius: 8px; font-size: 16px; }
        .category-filter select { padding: 12px; border: 2px solid #e0e0e0; border-radius: 8px; font-size: 16px; }
        .products-grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(300px, 1fr)); gap: 30px; margin-bottom: 40px; }
        .product-card { background: white; border-radius: 15px; overflow: hidden; box-shadow: 0 10px 30px rgba(0,0,0,0.15); transition: 0.3s; cursor: pointer; }
        .product-card:hover { transform: translateY(-5px); box-shadow: 0 15px 40px rgba(0,0,0,0.2); }
        .product-image { height: 200px; background: linear-gradient(135deg, #667eea 0%, #764ba2 100%); display: flex; align-items: center; justify-content: center; font-size: 4em; color: white; }
        .product-info { padding: 20px; }
        .product-title { font-size: 1.3em; font-weight: bold; margin-bottom: 10px; color: #333; }
        .product-category { color: #667eea; font-size: 0.9em; margin-bottom: 10px; text-transform: uppercase; }
        .product-description { color: #666; font-size: 0.95em; margin-bottom: 15px; height: 70px; overflow: hidden; }
        .product-price { font-size: 1.6em; font-weight: bold; color: #28a745; margin-bottom: 20px; }
        .product-actions { display: flex; gap: 10px; }
        .btn { flex: 1; padding: 12px; border: none; border-radius: 8px; font-size: 14px; font-weight: 600; cursor: pointer; transition: 0.3s; }
        .btn-primary { background: #667eea; color: white; }
        .btn-primary:hover { background: #5a67d8; }
        .btn-outline { background: transparent; border: 2px solid #667eea; color: #667eea; }
        .btn-outline:hover { background: #667eea; color: white; }
        .modal { display: none; position: fixed; top: 0; left: 0; width: 100%; height: 100%; background: rgba(0,0,0,0.5); align-items: center; justify-content: center; z-index: 1000; }
        .modal.active { display: flex; }
        .modal-content { background: white; padding: 40px; border-radius: 20px; max-width: 600px; width: 90%; position: relative; }
        .close { position: absolute; top: 20px; right: 20px; font-size: 28px; cursor: pointer; color: #999; }
        .close:hover { color: #333; }
        .notification { position: fixed; top: 20px; right: 20px; background: #28a745; color: white; padding: 15px 25px; border-radius: 10px; transform: translateX(400px); transition: 0.3s; z-index: 2000; }
        .notification.show { transform: translateX(0); }
        .stats { background: rgba(255,255,255,0.1); color: white; padding: 20px; border-radius: 15px; margin-top: 30px; text-align: center; }
    </style>
</head>
<body>
    <div class="notification" id="notification">✅ Товар добавлен в корзину!</div>
    <div class="container">
        <header><h1>🛍️ Интернет-магазин на C++</h1></header>
        <div class="filters">
            <div class="search"><input type="text" id="search" placeholder="🔍 Поиск..."></div>
            <div class="category-filter">
                <select id="category">
                    <option value="all">Все категории</option>
                    <option value="Электроника">Электроника</option>
                    <option value="Аудио">Аудио</option>
                    <option value="Мобильные устройства">Мобильные устройства</option>
                </select>
            </div>
        </div>
        <div class="products-grid" id="products"></div>
        <div class="stats" id="stats"></div>
    </div>

    <div class="modal" id="modal">
        <div class="modal-content">
            <span class="close" onclick="closeModal()">&times;</span>
            <div class="product-image" id="modalImage">📦</div>
            <h2 id="modalTitle"></h2>
            <div class="product-category" id="modalCategory"></div>
            <p class="product-description" id="modalDescription"></p>
            <div class="product-price" id="modalPrice"></div>
            <button class="btn btn-primary" onclick="addToCartFromModal()">➕ В корзину</button>
        </div>
    </div>

    <script>
        let allProducts = [];
        function showNotification() {
            document.getElementById('notification').classList.add('show');
            setTimeout(() => document.getElementById('notification').classList.remove('show'), 2000);
        }
        
        fetch('/api/products').then(r => r.json()).then(products => {
            allProducts = products;
            displayProducts(products);
            updateStats(products);
        });

        function displayProducts(products) {
            const container = document.getElementById('products');
            container.innerHTML = products.map(p => `
                <div class="product-card" onclick="showProduct('${p.id}')">
                    <div class="product-image">📦</div>
                    <div class="product-info">
                        <div class="product-title">${p.title}</div>
                        <div class="product-category">${p.category}</div>
                        <div class="product-description">${p.description}</div>
                        <div class="product-price">${p.price.toFixed(2).replace(/\B(?=(\d{3})+(?!\d))/g, ' ')} ₽</div>
                        <div class="product-actions">
                            <button class="btn btn-primary" onclick="event.stopPropagation(); addToCart('${p.id}')">➕ В корзину</button>
                            <button class="btn btn-outline" onclick="event.stopPropagation(); showProduct('${p.id}')">👁️ Детали</button>
                        </div>
                    </div>
                </div>
            `).join('');
        }

        function showProduct(id) {
            const p = allProducts.find(p => p.id === id);
            if (!p) return;
            document.getElementById('modalImage').textContent = '📦';
            document.getElementById('modalTitle').textContent = p.title;
            document.getElementById('modalCategory').textContent = p.category;
            document.getElementById('modalDescription').textContent = p.description;
            document.getElementById('modalPrice').textContent = p.price.toFixed(2).replace(/\B(?=(\d{3})+(?!\d))/g, ' ') + ' ₽';
            document.getElementById('modal').classList.add('active');
        }

        function closeModal() { document.getElementById('modal').classList.remove('active'); }
        function addToCart(id) { showNotification(); }
        function addToCartFromModal() { showNotification(); closeModal(); }

        function updateStats(products) {
            if (products.length === 0) return;
            document.getElementById('stats').innerHTML = `📊 Товаров: ${products.length} | 💰 Средняя цена: ${(products.reduce((s,p)=>s+p.price,0)/products.length).toFixed(2).replace(/\B(?=(\d{3})+(?!\d))/g, ' ')} ₽`;
        }

        document.getElementById('search').addEventListener('input', function() {
            const search = this.value.toLowerCase();
            const category = document.getElementById('category').value;
            const filtered = allProducts.filter(p => 
                (p.title.toLowerCase().includes(search) || p.description.toLowerCase().includes(search)) &&
                (category === 'all' || p.category === category)
            );
            displayProducts(filtered);
            updateStats(filtered);
        });

        document.getElementById('category').addEventListener('change', function() {
            document.getElementById('search').dispatchEvent(new Event('input'));
        });
    </script>
</body>
</html>
    )";
}

bool checkRole(const string& userId, const vector<string>& allowedRoles) {
    for (const auto& user : users) {
        if (user.id == userId) {
            for (const auto& role : allowedRoles) {
                if (user.role == role) return true;
            }
            break;
        }
    }
    return false;
}

map<string, string> parseHeaders(const string& request) {
    map<string, string> headers;
    istringstream iss(request);
    string line;
    getline(iss, line);
    while (getline(iss, line) && line != "\r") {
        size_t colon = line.find(':');
        if (colon != string::npos) {
            string key = line.substr(0, colon);
            string value = line.substr(colon + 2);
            if (!value.empty() && value.back() == '\r') value.pop_back();
            headers[key] = value;
        }
    }
    return headers;
}

string parseBody(const string& request, int contentLength) {
    size_t pos = request.find("\r\n\r\n");
    return (pos != string::npos) ? request.substr(pos + 4, contentLength) : "";
}

void handleRegister(int clientSocket, const string& body) {
    string email, fn, ln, pass;
    size_t p;
    
    p = body.find("\"email\"");
    if (p != string::npos) {
        p = body.find(":", p);
        p = body.find("\"", p);
        size_t e = body.find("\"", p + 1);
        email = body.substr(p + 1, e - p - 1);
    }
    
    p = body.find("\"first_name\"");
    if (p != string::npos) {
        p = body.find(":", p);
        p = body.find("\"", p);
        size_t e = body.find("\"", p + 1);
        fn = body.substr(p + 1, e - p - 1);
    }
    
    p = body.find("\"last_name\"");
    if (p != string::npos) {
        p = body.find(":", p);
        p = body.find("\"", p);
        size_t e = body.find("\"", p + 1);
        ln = body.substr(p + 1, e - p - 1);
    }
    
    p = body.find("\"password\"");
    if (p != string::npos) {
        p = body.find(":", p);
        p = body.find("\"", p);
        size_t e = body.find("\"", p + 1);
        pass = body.substr(p + 1, e - p - 1);
    }
    
    if (email.empty() || fn.empty() || ln.empty() || pass.empty()) {
        sendError(clientSocket, "All fields required", 400);
        return;
    }
    
    for (const auto& u : users) {
        if (u.email == email) {
            sendError(clientSocket, "Email already exists", 400);
            return;
        }
    }
    
    User newUser = {generateId(), email, fn, ln, hashPassword(pass), "user"};
    users.push_back(newUser);
    
    string json = "{\"id\":\"" + newUser.id + "\",\"email\":\"" + email + 
                  "\",\"first_name\":\"" + fn + "\",\"last_name\":\"" + ln + 
                  "\",\"role\":\"user\"}";
    sendJsonResponse(clientSocket, json, 201);
}

void handleLogin(int clientSocket, const string& body) {
    string email, pass;
    size_t p;
    
    p = body.find("\"email\"");
    if (p != string::npos) {
        p = body.find(":", p);
        p = body.find("\"", p);
        size_t e = body.find("\"", p + 1);
        email = body.substr(p + 1, e - p - 1);
    }
    
    p = body.find("\"password\"");
    if (p != string::npos) {
        p = body.find(":", p);
        p = body.find("\"", p);
        size_t e = body.find("\"", p + 1);
        pass = body.substr(p + 1, e - p - 1);
    }
    
    if (email.empty() || pass.empty()) {
        sendError(clientSocket, "Email and password required", 400);
        return;
    }
    
    for (const auto& user : users) {
        if (user.email == email) {
            if (!verifyPassword(pass, user.password_hash)) {
                sendError(clientSocket, "Invalid credentials", 401);
                return;
            }
            string at = generateAccessToken(user.id);
            string rt = generateRefreshToken(user.id);
            string json = "{\"accessToken\":\"" + at + "\",\"refreshToken\":\"" + rt + "\"}";
            sendJsonResponse(clientSocket, json);
            return;
        }
    }
    
    sendError(clientSocket, "Invalid credentials", 401);
}

void handleRefresh(int clientSocket, const string& body) {
    string rt;
    size_t p = body.find("\"refreshToken\"");
    if (p != string::npos) {
        p = body.find(":", p);
        p = body.find("\"", p);
        size_t e = body.find("\"", p + 1);
        rt = body.substr(p + 1, e - p - 1);
    }
    
    if (rt.empty()) {
        sendError(clientSocket, "refreshToken required", 400);
        return;
    }
    
    string uid;
    if (!verifyRefreshToken(rt, uid)) {
        sendError(clientSocket, "Invalid refresh token", 401);
        return;
    }
    
    refreshTokens.erase(rt);
    
    string json = "{\"accessToken\":\"" + generateAccessToken(uid) + 
                  "\",\"refreshToken\":\"" + generateRefreshToken(uid) + "\"}";
    sendJsonResponse(clientSocket, json);
}

void handleMe(int clientSocket, const string& auth) {
    string token;
    if (auth.find("Bearer ") == 0) {
        token = auth.substr(7);
    }
    
    string uid;
    if (!verifyAccessToken(token, uid)) {
        sendError(clientSocket, "Invalid token", 401);
        return;
    }
    
    for (const auto& u : users) {
        if (u.id == uid) {
            string json = "{\"id\":\"" + u.id + "\",\"email\":\"" + u.email + 
                          "\",\"first_name\":\"" + u.first_name + "\",\"last_name\":\"" + 
                          u.last_name + "\",\"role\":\"" + u.role + "\"}";
            sendJsonResponse(clientSocket, json);
            return;
        }
    }
    
    sendError(clientSocket, "User not found", 404);
}

void handleGetProducts(int clientSocket) {
    string json = "[";
    for (size_t i = 0; i < products.size(); i++) {
        if (i > 0) json += ",";
        json += "{\"id\":\"" + products[i].id + "\",\"title\":\"" + products[i].title + 
                "\",\"category\":\"" + products[i].category + "\",\"description\":\"" + 
                products[i].description + "\",\"price\":" + to_string(products[i].price) + "}";
    }
    json += "]";
    sendJsonResponse(clientSocket, json);
}

void handleGetProductById(int clientSocket, const string& id) {
    for (const auto& p : products) {
        if (p.id == id) {
            string json = "{\"id\":\"" + p.id + "\",\"title\":\"" + p.title + 
                          "\",\"category\":\"" + p.category + "\",\"description\":\"" + 
                          p.description + "\",\"price\":" + to_string(p.price) + "}";
            sendJsonResponse(clientSocket, json);
            return;
        }
    }
    sendError(clientSocket, "Product not found", 404);
}

void handleCreateProduct(int clientSocket, const string& body, const string& auth) {
    string token;
    if (auth.find("Bearer ") == 0) {
        token = auth.substr(7);
    }
    
    string uid;
    if (!verifyAccessToken(token, uid)) {
        sendError(clientSocket, "Invalid token", 401);
        return;
    }
    
    if (!checkRole(uid, {"seller", "admin"})) {
        sendError(clientSocket, "Forbidden", 403);
        return;
    }
    
    string title, cat, desc;
    double price = 0;
    size_t p;
    
    p = body.find("\"title\"");
    if (p != string::npos) {
        p = body.find(":", p);
        p = body.find("\"", p);
        size_t e = body.find("\"", p + 1);
        title = body.substr(p + 1, e - p - 1);
    }
    
    p = body.find("\"category\"");
    if (p != string::npos) {
        p = body.find(":", p);
        p = body.find("\"", p);
        size_t e = body.find("\"", p + 1);
        cat = body.substr(p + 1, e - p - 1);
    }
    
    p = body.find("\"description\"");
    if (p != string::npos) {
        p = body.find(":", p);
        p = body.find("\"", p);
        size_t e = body.find("\"", p + 1);
        desc = body.substr(p + 1, e - p - 1);
    }
    
    p = body.find("\"price\"");
    if (p != string::npos) {
        p = body.find(":", p);
        size_t e = body.find(",", p);
        if (e == string::npos) e = body.find("}", p);
        string priceStr = body.substr(p + 1, e - p - 1);
        price = stod(priceStr);
    }
    
    if (title.empty() || cat.empty() || desc.empty() || price <= 0) {
        sendError(clientSocket, "All fields required", 400);
        return;
    }
    
    Product newProduct = {generateId(), title, cat, desc, price};
    products.push_back(newProduct);
    
    string json = "{\"id\":\"" + newProduct.id + "\",\"title\":\"" + title + 
                  "\",\"category\":\"" + cat + "\",\"description\":\"" + desc + 
                  "\",\"price\":" + to_string(price) + "}";
    sendJsonResponse(clientSocket, json, 201);
}

void handleUpdateProduct(int clientSocket, const string& id, const string& body, const string& auth) {
    string token;
    if (auth.find("Bearer ") == 0) {
        token = auth.substr(7);
    }
    
    string uid;
    if (!verifyAccessToken(token, uid)) {
        sendError(clientSocket, "Invalid token", 401);
        return;
    }
    
    if (!checkRole(uid, {"seller", "admin"})) {
        sendError(clientSocket, "Forbidden", 403);
        return;
    }
    
    Product* product = nullptr;
    for (auto& p : products) {
        if (p.id == id) {
            product = &p;
            break;
        }
    }
    
    if (!product) {
        sendError(clientSocket, "Product not found", 404);
        return;
    }
    
    size_t p;
    
    p = body.find("\"title\"");
    if (p != string::npos) {
        p = body.find(":", p);
        p = body.find("\"", p);
        size_t e = body.find("\"", p + 1);
        product->title = body.substr(p + 1, e - p - 1);
    }
    
    p = body.find("\"category\"");
    if (p != string::npos) {
        p = body.find(":", p);
        p = body.find("\"", p);
        size_t e = body.find("\"", p + 1);
        product->category = body.substr(p + 1, e - p - 1);
    }
    
    p = body.find("\"description\"");
    if (p != string::npos) {
        p = body.find(":", p);
        p = body.find("\"", p);
        size_t e = body.find("\"", p + 1);
        product->description = body.substr(p + 1, e - p - 1);
    }
    
    p = body.find("\"price\"");
    if (p != string::npos) {
        p = body.find(":", p);
        size_t e = body.find(",", p);
        if (e == string::npos) e = body.find("}", p);
        string priceStr = body.substr(p + 1, e - p - 1);
        product->price = stod(priceStr);
    }
    
    string json = "{\"id\":\"" + product->id + "\",\"title\":\"" + product->title + 
                  "\",\"category\":\"" + product->category + "\",\"description\":\"" + 
                  product->description + "\",\"price\":" + to_string(product->price) + "}";
    sendJsonResponse(clientSocket, json);
}

void handleDeleteProduct(int clientSocket, const string& id, const string& auth) {
    string token;
    if (auth.find("Bearer ") == 0) {
        token = auth.substr(7);
    }
    
    string uid;
    if (!verifyAccessToken(token, uid)) {
        sendError(clientSocket, "Invalid token", 401);
        return;
    }
    
    if (!checkRole(uid, {"admin"})) {
        sendError(clientSocket, "Forbidden", 403);
        return;
    }
    
    for (size_t i = 0; i < products.size(); i++) {
        if (products[i].id == id) {
            products.erase(products.begin() + i);
            sendJsonResponse(clientSocket, "{\"message\":\"Product deleted\"}");
            return;
        }
    }
    
    sendError(clientSocket, "Product not found", 404);
}

void handleGetUsers(int clientSocket, const string& auth) {
    string token;
    if (auth.find("Bearer ") == 0) {
        token = auth.substr(7);
    }
    
    string uid;
    if (!verifyAccessToken(token, uid)) {
        sendError(clientSocket, "Invalid token", 401);
        return;
    }
    
    if (!checkRole(uid, {"admin"})) {
        sendError(clientSocket, "Forbidden", 403);
        return;
    }
    
    string json = "[";
    for (size_t i = 0; i < users.size(); i++) {
        if (i > 0) json += ",";
        json += "{\"id\":\"" + users[i].id + "\",\"email\":\"" + users[i].email + 
                "\",\"first_name\":\"" + users[i].first_name + "\",\"last_name\":\"" + 
                users[i].last_name + "\",\"role\":\"" + users[i].role + "\"}";
    }
    json += "]";
    sendJsonResponse(clientSocket, json);
}

void handleGetUserById(int clientSocket, const string& id, const string& auth) {
    string token;
    if (auth.find("Bearer ") == 0) {
        token = auth.substr(7);
    }
    
    string uid;
    if (!verifyAccessToken(token, uid)) {
        sendError(clientSocket, "Invalid token", 401);
        return;
    }
    
    if (!checkRole(uid, {"admin"})) {
        sendError(clientSocket, "Forbidden", 403);
        return;
    }
    
    for (const auto& u : users) {
        if (u.id == id) {
            string json = "{\"id\":\"" + u.id + "\",\"email\":\"" + u.email + 
                          "\",\"first_name\":\"" + u.first_name + "\",\"last_name\":\"" + 
                          u.last_name + "\",\"role\":\"" + u.role + "\"}";
            sendJsonResponse(clientSocket, json);
            return;
        }
    }
    
    sendError(clientSocket, "User not found", 404);
}

int main() {
    cout << "\n╔════════════════════════════════════════════════════════════╗\n";
    cout << "║     🚀 Запуск C++ Online Store API Server                 ║\n";
    cout << "╚════════════════════════════════════════════════════════════╝\n" << endl;
    
    initData();
    
    cout << "✅ Тестовые пользователи:\n";
    cout << "   admin@test.com / admin123 (Admin)\n";
    cout << "   seller@test.com / seller123 (Seller)\n";
    cout << "   user@test.com / user123 (User)\n\n";
    
    cout << "✅ Товаров загружено: " << products.size() << "\n";
    cout << "   Открой браузер: http://localhost:8080\n";
    cout << "   API: http://localhost:8080/api/products\n\n";

#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "WSAStartup failed" << endl;
        return 1;
    }
#endif

    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == -1) {
        cerr << "Failed to create socket" << endl;
        return 1;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == -1) {
        cerr << "Bind failed" << endl;
#ifdef _WIN32
        closesocket(serverSocket);
        WSACleanup();
#else
        close(serverSocket);
#endif
        return 1;
    }

    if (listen(serverSocket, 10) == -1) {
        cerr << "Listen failed" << endl;
#ifdef _WIN32
        closesocket(serverSocket);
        WSACleanup();
#else
        close(serverSocket);
#endif
        return 1;
    }

    cout << "╔════════════════════════════════════════════════════════════╗\n";
    cout << "║  🎯 Сервер запущен! http://localhost:8080                 ║\n";
    cout << "╚════════════════════════════════════════════════════════════╝\n";

    while (true) {
        sockaddr_in clientAddr;
#ifdef _WIN32
        int clientAddrSize = sizeof(clientAddr);
#else
        socklen_t clientAddrSize = sizeof(clientAddr);
#endif
        int clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientAddrSize);

        if (clientSocket >= 0) {
            char buffer[8192] = {0};
#ifdef _WIN32
            recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
#else
            recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
#endif
            string request(buffer);
            
            istringstream iss(request);
            string method, path, version;
            iss >> method >> path >> version;
            
            cout << "📨 [" << getCurrentTime() << "] " << method << " " << path << endl;
            
            auto headers = parseHeaders(request);
            
            string body;
            if (headers.find("Content-Length") != headers.end()) {
                int length = stoi(headers["Content-Length"]);
                body = parseBody(request, length);
            }
            
            string authHeader = headers["Authorization"];
            
            if (method == "GET" && path == "/") {
                sendResponse(clientSocket, getMainPage(), "text/html");
            }
            else if (method == "GET" && path == "/api/products") {
                handleGetProducts(clientSocket);
            }
            else if (method == "GET" && path.find("/api/products/") == 0) {
                string id = path.substr(14);
                handleGetProductById(clientSocket, id);
            }
            else if (method == "POST" && path == "/api/auth/register") {
                handleRegister(clientSocket, body);
            }
            else if (method == "POST" && path == "/api/auth/login") {
                handleLogin(clientSocket, body);
            }
            else if (method == "POST" && path == "/api/auth/refresh") {
                handleRefresh(clientSocket, body);
            }
            else if (method == "GET" && path == "/api/auth/me") {
                handleMe(clientSocket, authHeader);
            }
            else if (method == "POST" && path == "/api/products") {
                handleCreateProduct(clientSocket, body, authHeader);
            }
            else if (method == "PUT" && path.find("/api/products/") == 0) {
                string id = path.substr(14);
                handleUpdateProduct(clientSocket, id, body, authHeader);
            }
            else if (method == "DELETE" && path.find("/api/products/") == 0) {
                string id = path.substr(14);
                handleDeleteProduct(clientSocket, id, authHeader);
            }
            else if (method == "GET" && path == "/api/users") {
                handleGetUsers(clientSocket, authHeader);
            }
            else if (method == "GET" && path.find("/api/users/") == 0) {
                string id = path.substr(12);
                handleGetUserById(clientSocket, id, authHeader);
            }
            else {
                sendError(clientSocket, "Not found", 404);
            }
        }
    }

#ifdef _WIN32
    closesocket(serverSocket);
    WSACleanup();
#else
    close(serverSocket);
#endif

    return 0;
}