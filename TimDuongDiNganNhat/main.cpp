#include <vector>
#include <unordered_map>
#include <cmath>
#include <windows.h>
#include <string>
#include <sstream>
#include <fstream>
#include <iostream>
#include "Graph.h"
#include <winhttp.h>
#include <cctype>
#include <cstdio>

#pragma comment(lib, "winhttp.lib")

using namespace std;

string layThuocTinh(string line, string tenThuocTinh)
{
    string key = tenThuocTinh + "=\"";

    size_t start = line.find(key);

    if (start == string::npos)
        return "";

    start += key.length();

    size_t end = line.find("\"", start);

    if (end == string::npos)
        return "";

    return line.substr(start, end - start);
}


void docNodeOSM(
    Graph& g,
    unordered_map<long long, int>& viTriNode)
{
    ifstream file("Data/ban_do.osm");

    if (!file.is_open())
    {
        cout << "KHONG MO DUOC FILE OSM!" << endl;
        return;
    }

    string line;
    int soNode = 0;

    while (getline(file, line))
    {
        if (line.find("<node ") != string::npos)
        {
            string id = layThuocTinh(line, "id");
            string lat = layThuocTinh(line, "lat");
            string lon = layThuocTinh(line, "lon");

            if (id != "" && lat != "" && lon != "")
            {
                long long maNode = stoll(id);
                double viDo = stod(lat);
                double kinhDo = stod(lon);

                string tenNode = "Node_" + id;

                // Chi so cua node trong Graph
                int chiSo = soNode;

                g.addVertex(
                    maNode,
                    tenNode,
                    viDo,
                    kinhDo
                );

                // Luu ID OSM va chi so Graph
                viTriNode[maNode] = chiSo;

                soNode++;
            }
        }
    }

    file.close();

    cout << "DA DOC THANH CONG "
        << soNode << " NODE OSM!" << endl;

    cout << "DA TAO BANG ANH XA NODE!" << endl;
}



void docWayOSM()
{
    ifstream file("Data/ban_do.osm");

    if (!file.is_open())
    {
        cout << "KHONG MO DUOC FILE OSM!" << endl;
        return;
    }

    string line;
    string maWay;
    string loaiDuong;
    string tenDuong;

    bool dangDocWay = false;

    int soNodeTrongWay = 0;
    int soWayDuong = 0;

    while (getline(file, line))
    {
        // Bat dau mot Way moi
        if (line.find("<way ") != string::npos)
        {
            dangDocWay = true;

            maWay = layThuocTinh(line, "id");
            loaiDuong = "";
            tenDuong = "";
            soNodeTrongWay = 0;
        }
        else if (dangDocWay)
        {
            // Dem cac node thuoc Way
            if (line.find("<nd ") != string::npos)
            {
                soNodeTrongWay++;
            }

            // Doc cac the tag
            if (line.find("<tag ") != string::npos)
            {
                string k = layThuocTinh(line, "k");
                string v = layThuocTinh(line, "v");

                if (k == "highway")
                    loaiDuong = v;

                if (k == "name")
                    tenDuong = v;
            }

            // Ket thuc Way
            if (line.find("</way>") != string::npos)
            {
                if (loaiDuong != "")
                {
                    soWayDuong++;

                    if (soWayDuong <= 10)
                    {
                        cout << "\nID Way: " << maWay << endl;
                        cout << "Loai duong: "
                            << loaiDuong << endl;

                        cout << "Ten duong: "
                            << (tenDuong == "" ?
                                "Khong co ten" : tenDuong)
                            << endl;

                        cout << "So node: "
                            << soNodeTrongWay << endl;

                        cout << "------------------------"
                            << endl;
                    }
                }

                dangDocWay = false;
            }
        }
    }

    file.close();

    cout << "\nTong so Way la duong giao thong: "
        << soWayDuong << endl;
}


double tinhKhoangCach(
    double lat1, double lon1,
    double lat2, double lon2)
{
    const double PI = 3.14159265358979323846;
    const double R = 6371000.0;

    // Chuyen do sang radian
    lat1 = lat1 * PI / 180.0;
    lon1 = lon1 * PI / 180.0;

    lat2 = lat2 * PI / 180.0;
    lon2 = lon2 * PI / 180.0;

    double dLat = lat2 - lat1;
    double dLon = lon2 - lon1;

    double a =
        pow(sin(dLat / 2), 2) +
        cos(lat1) * cos(lat2) *
        pow(sin(dLon / 2), 2);

    double c = 2 * atan2(sqrt(a), sqrt(1 - a));

    return R * c;
}


void docVaTaoCanhOSM(
    Graph& g,
    unordered_map<long long, int>& viTriNode)
{
    ifstream file("Data/ban_do.osm");

    if (!file.is_open())
    {
        cout << "KHONG MO DUOC FILE OSM!" << endl;
        return;
    }

    string line;

    vector<long long> danhSachNode;

    string loaiDuong;
    string chieuDuong;

    bool dangDocWay = false;

    int soCanh = 0;

    while (getline(file, line))
    {
        if (line.find("<way ") != string::npos)
        {
            dangDocWay = true;

            danhSachNode.clear();
            loaiDuong = "";
            chieuDuong = "";
        }
        else if (dangDocWay)
        {
            // Lay ID cac node trong Way
            if (line.find("<nd ") != string::npos)
            {
                string ref = layThuocTinh(line, "ref");

                if (ref != "")
                    danhSachNode.push_back(stoll(ref));
            }

            // Doc cac thuoc tinh cua Way
            if (line.find("<tag ") != string::npos)
            {
                string k = layThuocTinh(line, "k");
                string v = layThuocTinh(line, "v");

                if (k == "highway")
                    loaiDuong = v;

                if (k == "oneway")
                    chieuDuong = v;
            }

            // Ket thuc Way
            if (line.find("</way>") != string::npos)
            {
                if (loaiDuong != "")
                {
                    bool motChieu = (chieuDuong == "yes" ||
                        chieuDuong == "1" ||
                        chieuDuong == "true" ||
                        chieuDuong == "-1");

                    for (int i = 0;
                        i < (int)danhSachNode.size() - 1;
                        i++)
                    {
                        long long id1 = danhSachNode[i];
                        long long id2 = danhSachNode[i + 1];

                        // Kiem tra hai node co ton tai khong
                        if (viTriNode.find(id1) == viTriNode.end() ||
                            viTriNode.find(id2) == viTriNode.end())
                        {
                            continue;
                        }

                        int u = viTriNode[id1];
                        int v = viTriNode[id2];

                        // Tinh khoang cach giua hai node
                        double lat1 = g.getLatitude(u);
                        double lon1 = g.getLongitude(u);

                        double lat2 = g.getLatitude(v);
                        double lon2 = g.getLongitude(v);

                        double khoangCach = tinhKhoangCach(
                            lat1, lon1,
                            lat2, lon2
                        );

                        // Tao canh
                        if (chieuDuong == "-1")
                        {
                            // Duong mot chieu nguoc
                            g.addEdge(v, u, khoangCach, true);
                        }
                        else
                        {
                            g.addEdge(u, v, khoangCach, motChieu);
                        }

                        soCanh++;
                    }
                }

                dangDocWay = false;
            }
        }
    }

    file.close();

    cout << "\nDA TAO THANH CONG "
        << soCanh << " CANH OSM!" << endl;
}

string maHoaURL(string text)
{
    string result = "";

    for (unsigned char c : text)
    {
        if (isalnum(c) || c == '-' || c == '_' ||
            c == '.' || c == '~')
        {
            result += c;
        }
        else if (c == ' ')
        {
            result += "%20";
        }
        else
        {
            char buffer[4];
            sprintf_s(buffer, "%%%02X", c);
            result += buffer;
        }
    }

    return result;
}

string layGiaTriJSON(string json, string ten)
{
    string key = "\"" + ten + "\":\"";

    size_t start = json.find(key);

    if (start == string::npos)
        return "";

    start += key.length();

    size_t end = json.find("\"", start);

    if (end == string::npos)
        return "";

    return json.substr(start, end - start);
}

bool timToaDo(string diaChi, double& viDo, double& kinhDo)
{
    string url = "/search?q=" + maHoaURL(diaChi)
        + "&format=jsonv2&limit=1";

    HINTERNET hSession = WinHttpOpen(
        L"TimDuongDiNganNhat/1.0",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS,
        0
    );

    if (!hSession)
        return false;

    HINTERNET hConnect = WinHttpConnect(
        hSession,
        L"nominatim.openstreetmap.org",
        INTERNET_DEFAULT_HTTPS_PORT,
        0
    );

    if (!hConnect)
    {
        WinHttpCloseHandle(hSession);
        return false;
    }

    int size = MultiByteToWideChar(
        CP_UTF8, 0, url.c_str(), -1, NULL, 0
    );

    wstring duongDan(size, 0);

    MultiByteToWideChar(
        CP_UTF8, 0, url.c_str(), -1,
        &duongDan[0], size
    );

    HINTERNET hRequest = WinHttpOpenRequest(
        hConnect,
        L"GET",
        duongDan.c_str(),
        NULL,
        WINHTTP_NO_REFERER,
        WINHTTP_DEFAULT_ACCEPT_TYPES,
        WINHTTP_FLAG_SECURE
    );

    if (!hRequest)
    {
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return false;
    }

    bool thanhCong = false;

    if (WinHttpSendRequest(
        hRequest,
        WINHTTP_NO_ADDITIONAL_HEADERS,
        0,
        WINHTTP_NO_REQUEST_DATA,
        0,
        0,
        0
    ) &&
        WinHttpReceiveResponse(hRequest, NULL))
    {
        string response = "";
        DWORD bytesRead = 0;
        char buffer[4096];

        do
        {
            bytesRead = 0;

            if (WinHttpReadData(
                hRequest,
                buffer,
                sizeof(buffer),
                &bytesRead))
            {
                response.append(buffer, bytesRead);
            }
            else
            {
                break;
            }

        } while (bytesRead > 0);

        string lat = layGiaTriJSON(response, "lat");
        string lon = layGiaTriJSON(response, "lon");

        if (lat != "" && lon != "")
        {
            viDo = stod(lat);
            kinhDo = stod(lon);
            thanhCong = true;
        }
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);

    return thanhCong;
}

int timNodeGanNhat(
    Graph& g,
    double viDo,
    double kinhDo,
    double& khoangCachGanNhat)
{
    int nodeGanNhat = -1;
    khoangCachGanNhat = 1e18;

    for (int i = 0; i < g.getVertexCount(); i++)
    {
        // Bo qua node khong co duong ket noi
        if (g.getDegree(i) == 0)
            continue;

        double lat = g.getLatitude(i);
        double lon = g.getLongitude(i);

        double khoangCach = tinhKhoangCach(
            viDo,
            kinhDo,
            lat,
            lon
        );

        if (khoangCach < khoangCachGanNhat)
        {
            khoangCachGanNhat = khoangCach;
            nodeGanNhat = i;
        }
    }

    return nodeGanNhat;
}



int main()
{
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    // ==========================================
    // 1. KHOI TAO VA DOC DU LIEU OSM
    // ==========================================

    cout << "===== KHOI TAO DO THI OSM =====" << endl;

    Graph gOSM;

    unordered_map<long long, int> viTriNode;

    docNodeOSM(gOSM, viTriNode);
    docVaTaoCanhOSM(gOSM, viTriNode);

    cout << "\n===== THONG TIN DO THI OSM =====" << endl;

    cout << "Tong so dinh: "
        << gOSM.getVertexCount() << endl;

    cout << "Tong so cung: "
        << gOSM.getArcCount() << endl;

    // ==========================================
    // 2. KIEM TRA DO THI OSM
    // ==========================================

    int dinhCoKetNoi = -1;

    for (int i = 0; i < gOSM.getVertexCount(); i++)
    {
        if (gOSM.getDegree(i) > 0)
        {
            dinhCoKetNoi = i;
            break;
        }
    }

    if (dinhCoKetNoi != -1)
    {
        cout << "\nDinh co ket noi dau tien: "
            << dinhCoKetNoi << endl;

        cout << "So dinh di den duoc tu dinh nay: "
            << gOSM.getReachableVertexCount(dinhCoKetNoi)
            << endl;
    }
    else
    {
        cout << "Do thi khong co cung nao!" << endl;
    }

    cout << "So dinh trong thanh phan lien thong lon nhat: "
        << gOSM.getLargestConnectedComponent() << endl;

    // ==========================================
    // 3. HIEN THI THONG TIN DUONG OSM
    // ==========================================

    docWayOSM();

    ifstream file("Data/ban_do.osm");

    if (!file.is_open())
    {
        cout << "KHONG MO DUOC FILE OSM!" << endl;
        return 0;
    }

    cout << "MO FILE OSM THANH CONG!" << endl;
    file.close();

    // ==========================================
    // 4. NHAP DIA CHI XUAT PHAT VA DIA CHI DICH
    // ==========================================

    string diaChiXuatPhat;
    string diaChiDich;

    double latXuatPhat, lonXuatPhat;
    double latDich, lonDich;

    cout << "\n===== NHAP DIA CHI =====" << endl;

    cout << "Nhap dia chi xuat phat: ";
    getline(cin, diaChiXuatPhat);

    cout << "Nhap dia chi dich: ";
    getline(cin, diaChiDich);

    // ==========================================
    // 5. TIM TOA DO GPS BANG NOMINATIM
    // ==========================================

    cout << "\n===== TIM TOA DO DIA CHI =====" << endl;

    if (!timToaDo(diaChiXuatPhat, latXuatPhat, lonXuatPhat))
    {
        cout << "Khong tim thay dia chi xuat phat!" << endl;
        return 0;
    }

    cout << "Da tim thay toa do xuat phat!" << endl;
    cout << "Vi do: " << latXuatPhat << endl;
    cout << "Kinh do: " << lonXuatPhat << endl;

    // Cho it nhat 1 giay truoc khi gui yeu cau tiep theo
    Sleep(1100);

    if (!timToaDo(diaChiDich, latDich, lonDich))
    {
        cout << "Khong tim thay dia chi dich!" << endl;
        return 0;
    }

    cout << "\nDa tim thay toa do dich!" << endl;
    cout << "Vi do: " << latDich << endl;
    cout << "Kinh do: " << lonDich << endl;

    // ==========================================
    // 6. TIM NODE OSM GAN NHAT
    // ==========================================

    double kcXuatPhat, kcDich;

    int nodeXuatPhat = timNodeGanNhat(
        gOSM,
        latXuatPhat,
        lonXuatPhat,
        kcXuatPhat
    );

    int nodeDich = timNodeGanNhat(
        gOSM,
        latDich,
        lonDich,
        kcDich
    );

    if (nodeXuatPhat == -1 || nodeDich == -1)
    {
        cout << "Khong tim thay node OSM phu hop!" << endl;
        return 0;
    }

    cout << "\n===== KET QUA TIM NODE =====" << endl;

    cout << "Node xuat phat: " << nodeXuatPhat << endl;
    cout << "Khoang cach den node: "
        << kcXuatPhat << " met" << endl;

    cout << "Node dich: " << nodeDich << endl;
    cout << "Khoang cach den node: "
        << kcDich << " met" << endl;

    // ==========================================
    // 7. TAO DO THI MO PHONG DE KIEM THU DIJKSTRA
    // ==========================================

    Graph g;

    g.addVertex(0, "Nha");
    g.addVertex(1, "Giao lo B");
    g.addVertex(2, "Giao lo C");
    g.addVertex(3, "Giao lo D");
    g.addVertex(4, "Giao lo E");
    g.addVertex(5, "Giao lo F");
    g.addVertex(6, "Giao lo G");
    g.addVertex(7, "Truong");

    // Them cac canh va khoang cach (km)
    g.addEdge(0, 1, 2);
    g.addEdge(0, 2, 4);
    g.addEdge(1, 2, 1);
    g.addEdge(1, 3, 5);
    g.addEdge(2, 3, 2);
    g.addEdge(2, 4, 4);
    g.addEdge(3, 5, 3);
    g.addEdge(4, 5, 1);
    g.addEdge(5, 6, 2);
    g.addEdge(6, 7, 1);
    g.addEdge(5, 7, 5);

    cout << "\nDA TAO DO THI MO PHONG THANH CONG!" << endl;

    g.displayGraph();

    // Tim duong di ngan nhat tren do thi mau
    ShortestPathResult result = g.dijkstra(0, 7);

    if (result.found)
    {
        cout << "\n===== DUONG DI NGAN NHAT =====" << endl;

        for (int i = 0; i < result.path.size(); i++)
        {
            cout << g.getVertexName(result.path[i]);

            if (i < result.path.size() - 1)
                cout << " -> ";
        }

        cout << "\nTong khoang cach: "
            << result.distance << " km" << endl;
    }
    else
    {
        cout << "\nKhong tim thay duong di!" << endl;
    }

    // ==========================================
    // 8. KIEM THU DUONG MOT CHIEU
    // ==========================================

    cout << "\n===== KIEM THU DUONG MOT CHIEU =====" << endl;

    Graph testGraph;

    testGraph.addVertex(0, "A");
    testGraph.addVertex(1, "B");
    testGraph.addVertex(2, "C");

    // Duong mot chieu A -> B
    testGraph.addEdge(0, 1, 2, true);

    // Duong hai chieu B <-> C
    testGraph.addEdge(1, 2, 3);

    // Kiem tra A den C
    ShortestPathResult test1 = testGraph.dijkstra(0, 2);

    if (test1.found)
    {
        cout << "A den C: Tim thay duong di, "
            << test1.distance << " km" << endl;
    }
    else
    {
        cout << "A den C: Khong tim thay duong di" << endl;
    }

    // Kiem tra B den A
    ShortestPathResult test2 = testGraph.dijkstra(1, 0);

    if (test2.found)
    {
        cout << "B den A: Tim thay duong di, "
            << test2.distance << " km" << endl;
    }
    else
    {
        cout << "B den A: Khong tim thay duong di" << endl;
    }

    // ==========================================
// TIM DUONG DI NGAN NHAT TREN DO THI OSM
// ==========================================

    cout << "\n===== TIM DUONG DI TREN BAN DO OSM =====" << endl;

    ShortestPathResult ketQuaOSM = gOSM.dijkstra(
        nodeXuatPhat,
        nodeDich
    );

    if (ketQuaOSM.found)
    {
        cout << "\n===== TOA DO CAC NODE TREN DUONG DI =====\n";

        for (int i = 0; i < ketQuaOSM.path.size(); i++)
        {
            int node = ketQuaOSM.path[i];

            cout << "Node " << i + 1 << ": ";
            cout << "Vi do = " << gOSM.getLatitude(node);
            cout << ", Kinh do = " << gOSM.getLongitude(node);
            cout << endl;
        }
    }

    if (ketQuaOSM.found)
    {
        ofstream fileDuongDi("duong_di.txt");

        if (fileDuongDi.is_open())
        {
            for (int i = 0; i < ketQuaOSM.path.size(); i++)
            {
                int node = ketQuaOSM.path[i];

                fileDuongDi << gOSM.getLatitude(node)
                    << ","
                    << gOSM.getLongitude(node)
                    << endl;
            }

            fileDuongDi.close();

            cout << "\nDa luu toa do duong di vao file duong_di.txt\n";
        }
        else
        {
            cout << "\nKhong the tao file duong_di.txt\n";
        }
    }
    if (ketQuaOSM.found)
    {
        cout << "Tim thay duong di!" << endl;

        cout << "So node tren duong di: "
            << ketQuaOSM.path.size() << endl;

        cout << "Tong khoang cach: "
            << ketQuaOSM.distance << " met" << endl;
    }
    else
    {
        cout << "Khong tim thay duong di giua hai dia diem!" << endl;
    }

    // ==========================================
    // 9. KIEM THU KHOANG CACH HAVERSINE
    // ==========================================

    double khoangCach = tinhKhoangCach(
        10.762123, 106.682456,
        10.762456, 106.682789
    );

    cout << "\nKhoang cach kiem tra: "
        << khoangCach << " met" << endl;

    cout << "\n===== KET THUC CHUONG TRINH =====" << endl;

    return 0;
}


