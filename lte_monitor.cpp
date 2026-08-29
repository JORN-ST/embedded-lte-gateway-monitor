// Author: Andre - Embedded LTE Gateway Monitor v2.0
// Features: Temp file IPC + JSON API + External WebUI
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <chrono>
#include <mutex>
#include <cstdlib>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

struct Signal { int rssi, rsrp, rsrq; std::string quality; long timestamp; };
const std::string TEMP_FILE = "/tmp/lte_signal.txt";
const std::string WEB_FILE = "web/index.html";
Signal g_signal{ -75, -92, -11, "GOOD", 0 };
std::mutex g_mutex;

void createTempFile() {
    std::ofstream f(TEMP_FILE);
    f << (-70 - (rand()%35)) << " " << (-90 - (rand()%25)) << " " << (-10 - (rand()%12)) << "\n";
}

Signal readFromTempFile() {
    Signal s;
    std::ifstream f(TEMP_FILE);
    if(!f){ createTempFile(); f.open(TEMP_FILE); }
    f >> s.rssi >> s.rsrp >> s.rsrq;
    s.timestamp = time(nullptr);
    if(s.rssi > -80) s.quality="EXCELLENT";
    else if(s.rssi > -95) s.quality="GOOD";
    else s.quality="WEAK";
    return s;
}

std::string toJson(const Signal& s) {
    return "{\"rssi\":"+std::to_string(s.rssi)+",\"rsrp\":"+std::to_string(s.rsrp)+",\"rsrq\":"+std::to_string(s.rsrq)+",\"quality\":\""+s.quality+"\",\"timestamp\":"+std::to_string(s.timestamp)+",\"source\":\""+TEMP_FILE+"\"}";
}

std::string loadWebFile() {
    std::ifstream f(WEB_FILE);
    if(!f) return "<h1>Missing web/index.html - run from project root</h1>";
    std::stringstream ss; ss << f.rdbuf(); return ss.str();
}

void httpServer() {
    int fd=socket(AF_INET,SOCK_STREAM,0);
    int opt=1; setsockopt(fd,SOL_SOCKET,SO_REUSEADDR,&opt,sizeof(opt));
    sockaddr_in a{AF_INET,htons(8080),INADDR_ANY};
    bind(fd,(sockaddr*)&a,sizeof(a)); listen(fd,10);
    std::cout << "[WEB] http://localhost:8080\n[API] http://localhost:8080/api/signal\n";

    while(true){
        int c=accept(fd,nullptr,nullptr);
        char buf[2048]={0}; recv(c,buf,sizeof(buf)-1,0);
        std::string req(buf);

        std::string body, contentType="text/html";
        if(req.find("GET /api/signal")!=std::string::npos){
            Signal s; { std::lock_guard<std::mutex> l(g_mutex); s=g_signal; }
            body = toJson(s);
            contentType = "application/json";
        } else {
            body = loadWebFile();
        }

        std::string resp = "HTTP/1.1 200 OK\r\nContent-Type: "+contentType+"\r\nAccess-Control-Allow-Origin: *\r\nContent-Length: "+std::to_string(body.size())+"\r\n\r\n"+body;
        send(c,resp.c_str(),resp.size(),0);
        close(c);
    }
}

int main(){
    srand(time(nullptr));
    std::cout << "=== Andre - LTE Monitor v2.0 JSON API ===\n";
    std::thread([]{while(true){createTempFile(); std::this_thread::sleep_for(std::chrono::seconds(3));}}).detach();
    std::thread(httpServer).detach();
    while(true){
        auto s=readFromTempFile();
        { std::lock_guard<std::mutex> l(g_mutex); g_signal=s; }
        std::cout << "[LTE] "<<s.rssi<<" dBm "<<s.quality<<" -> "<<toJson(s)<<"\n";
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }
}