#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "Shell32.lib")
#include <iomanip>
#include <cstdlib>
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

// Loc chi giu lai cac loai duong danh cho phuong tien giao thong hop le
bool laDuongGiaoThongHopLe(const string& loaiDuong)
{
    return (
        loaiDuong == "motorway" || loaiDuong == "motorway_link" ||
        loaiDuong == "trunk" || loaiDuong == "trunk_link" ||
        loaiDuong == "primary" || loaiDuong == "primary_link" ||
        loaiDuong == "secondary" || loaiDuong == "secondary_link" ||
        loaiDuong == "tertiary" || loaiDuong == "tertiary_link" ||
        loaiDuong == "unclassified" ||
        loaiDuong == "residential" ||
        loaiDuong == "living_street" ||
        loaiDuong == "service"
        );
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
    string tenDuong;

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
            tenDuong = "";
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

                if (k == "name")
                    tenDuong = v;
            }

            // Ket thuc Way
            if (line.find("</way>") != string::npos)
            {
                if (laDuongGiaoThongHopLe(loaiDuong))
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

                        // Tao canh kem ten duong
                        if (chieuDuong == "-1")
                        {
                            // Duong mot chieu nguoc
                            g.addEdge(v, u, khoangCach, true, tenDuong);
                        }
                        else
                        {
                            g.addEdge(u, v, khoangCach, motChieu, tenDuong);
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
    string key = "\"" + ten + "\"";
    size_t pos = json.find(key);

    if (pos == string::npos)
        return "";

    pos = json.find(":", pos + key.length());
    if (pos == string::npos)
        return "";
    pos++;

    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t'))
        pos++;

    if (pos >= json.size())
        return "";

    if (json[pos] == '\"')
    {
        pos++;
        size_t end = json.find("\"", pos);
        if (end == string::npos)
            return "";
        return json.substr(pos, end - pos);
    }
    else
    {
        size_t end = json.find_first_of(",}\n\r", pos);
        if (end == string::npos)
            return "";
        return json.substr(pos, end - pos);
    }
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

// ==========================================
// CAC HAM BO SUNG CHO GIAO DIEN, TIM KIEM OSM VA LO TRINH
// ==========================================

struct DiaDiemMau
{
    string ten;
    double lat;
    double lon;
};

struct DiaDiemOSM
{
    string ten;
    double lat;
    double lon;
};

string chuyenChuThuong(const string& s)
{
    string res = s;
    for (size_t i = 0; i < res.size(); i++)
    {
        res[i] = (char)tolower((unsigned char)res[i]);
    }
    return res;
}

// Tim cac dia diem (node co gan tag name) ngay trong file Data/ban_do.osm
vector<DiaDiemOSM> timDiaDiemTheoTuKhoaOSM(const string& tuKhoa)
{
    vector<DiaDiemOSM> ketQua;
    ifstream file("Data/ban_do.osm");
    if (!file.is_open())
        return ketQua;

    string line;
    string tenHienTai = "";
    double latNode = 0.0;
    double lonNode = 0.0;
    bool dangDocNode = false;

    string kwLower = chuyenChuThuong(tuKhoa);

    while (getline(file, line))
    {
        if (line.find("<node ") != string::npos)
        {
            tenHienTai = "";
            string sLat = layThuocTinh(line, "lat");
            string sLon = layThuocTinh(line, "lon");
            if (sLat != "" && sLon != "")
            {
                latNode = stod(sLat);
                lonNode = stod(sLon);
            }

            if (line.find("/>") != string::npos)
            {
                dangDocNode = false;
            }
            else
            {
                dangDocNode = true;
            }
        }
        else if (dangDocNode)
        {
            if (line.find("<tag ") != string::npos)
            {
                if (layThuocTinh(line, "k") == "name")
                    tenHienTai = layThuocTinh(line, "v");
            }
            else if (line.find("</node>") != string::npos)
            {
                if (tenHienTai != "")
                {
                    string tenLower = chuyenChuThuong(tenHienTai);
                    if (tenLower.find(kwLower) != string::npos)
                    {
                        ketQua.push_back({ tenHienTai, latNode, lonNode });
                        if (ketQua.size() >= 15)
                            break;
                    }
                }
                dangDocNode = false;
            }
        }
    }

    file.close();
    return ketQua;
}

// Hien thi lo trinh chi tiet theo tung ten duong va do dai chang
void hienThiLoTrinhChiTiet(const Graph& g, const ShortestPathResult& kq)
{
    if (!kq.found || kq.path.size() < 2)
        return;

    cout << "\n===== LO TRINH CHI TIET THEO TEN DUONG =====\n";

    string duongHienTai = "";
    double quangDuongChang = 0.0;
    int buoc = 1;

    for (size_t i = 0; i + 1 < kq.path.size(); i++)
    {
        int u = kq.path[i];
        int v = kq.path[i + 1];

        double doan = tinhKhoangCach(
            g.getLatitude(u), g.getLongitude(u),
            g.getLatitude(v), g.getLongitude(v)
        );

        string tenEdge = g.getEdgeStreetName(u, v);
        if (tenEdge.empty())
            tenEdge = "Duong chua ro ten";

        if (i == 0)
        {
            duongHienTai = tenEdge;
            quangDuongChang = doan;
        }
        else if (tenEdge == duongHienTai)
        {
            quangDuongChang += doan;
        }
        else
        {
            cout << buoc++ << ". Di theo " << duongHienTai << " - ";
            if (quangDuongChang >= 1000.0)
                cout << fixed << setprecision(2) << (quangDuongChang / 1000.0) << " km\n";
            else
                cout << fixed << setprecision(0) << quangDuongChang << " m\n";

            duongHienTai = tenEdge;
            quangDuongChang = doan;
        }
    }

    cout << buoc << ". Di theo " << duongHienTai << " - ";
    if (quangDuongChang >= 1000.0)
        cout << fixed << setprecision(2) << (quangDuongChang / 1000.0) << " km\n";
    else
        cout << fixed << setprecision(0) << quangDuongChang << " m\n";

    // Uoc tinh thoi gian di chuyen (van toc trung binh 30 km/h ~ 8.33 m/s)
    double thoiGianPhut = (kq.distance / 1000.0) / 30.0 * 60.0;
    cout << "Thoi gian di chuyen uoc tinh (30 km/h): ~"
        << fixed << setprecision(1) << thoiGianPhut << " phut\n";
}

string nhapChuoiKhongRong(const string& loiNhac)
{
    string s = "";
    while (true)
    {
        cout << loiNhac;
        getline(cin, s);
        size_t dau = s.find_first_not_of(" \t\r\n");
        if (dau == string::npos)
        {
            cout << "Khong duoc de trong! Vui long nhap lai.\n";
            continue;
        }
        size_t cuoi = s.find_last_not_of(" \t\r\n");
        return s.substr(dau, cuoi - dau + 1);
    }
}

int nhapSoNguyen(const string& loiNhac)
{
    int x;
    while (true)
    {
        cout << loiNhac;
        if (cin >> x)
        {
            cin.ignore(10000, '\n');
            return x;
        }
        cout << "Gia tri khong hop le! Vui long nhap so.\n";
        cin.clear();
        cin.ignore(10000, '\n');
    }
}

double nhapSoThuc(const string& loiNhac)
{
    double x;
    while (true)
    {
        cout << loiNhac;
        if (cin >> x)
        {
            cin.ignore(10000, '\n');
            return x;
        }
        cout << "Toa do khong hop le! Vui long nhap so thuc.\n";
        cin.clear();
        cin.ignore(10000, '\n');
    }
}

void kiemThuDoThiMau()
{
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

    // Kiem thu duong mot chieu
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

    // Kiem thu khoang cach Haversine
    double khoangCach = tinhKhoangCach(
        10.762123, 106.682456,
        10.762456, 106.682789
    );

    cout << "\nKhoang cach kiem tra: "
        << khoangCach << " met" << endl;
}

void thucHienTimDuong(
    Graph& gOSM,
    double latXuatPhat,
    double lonXuatPhat,
    double latDich,
    double lonDich)
{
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
        return;
    }

    cout << "\n===== KET QUA TIM NODE =====" << endl;

    cout << "Node xuat phat: " << nodeXuatPhat << endl;
    cout << "Khoang cach den node: "
        << kcXuatPhat << " met" << endl;
    if (kcXuatPhat > 500.0)
        cout << "[Canh bao] Diem xuat phat cach xa duong trong du lieu ban do (> 500m)!" << endl;

    cout << "Node dich: " << nodeDich << endl;
    cout << "Khoang cach den node: "
        << kcDich << " met" << endl;
    if (kcDich > 500.0)
        cout << "[Canh bao] Diem dich cach xa duong trong du lieu ban do (> 500m)!" << endl;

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

        // Hien thi lo trinh chi tiet theo ten duong
        hienThiLoTrinhChiTiet(gOSM, ketQuaOSM);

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

        cout << "Tim thay duong di!" << endl;

        cout << "So node tren duong di: "
            << ketQuaOSM.path.size() << endl;

        cout << "Tong khoang cach: "
            << fixed << setprecision(2) << ketQuaOSM.distance << " met";
        if (ketQuaOSM.distance >= 1000.0)
            cout << " (" << fixed << setprecision(2) << ketQuaOSM.distance / 1000.0 << " km)";
        cout << endl;

        xuatBanDoHTML(gOSM, ketQuaOSM, "ban_do.html");

        // Tu dong mo ban_do.html bang trinh duyet mac dinh
        ShellExecuteA(NULL, "open", "ban_do.html", NULL, NULL, SW_SHOWNORMAL);
    }
    else
    {
        cout << "Khong tim thay duong di giua hai dia diem!" << endl;
    }
}

void hienThiThongKeOSM(const Graph& gOSM)
{
    cout << "\n===== THONG TIN DO THI OSM =====" << endl;

    cout << "Tong so dinh: "
        << gOSM.getVertexCount() << endl;

    cout << "Tong so cung: "
        << gOSM.getArcCount() << endl;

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
        cout << "Dinh co ket noi dau tien: "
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
        << gOSM.getLargestConnectedComponentCached() << endl;
}

// ==========================================
// GIAO DIEN WINDOWS - BO SUNG
// Khong thay doi cac ham xu ly cu
// ==========================================

#define ID_LAT_DI 101
#define ID_LON_DI 102
#define ID_LAT_DEN 103
#define ID_LON_DEN 104
#define ID_TIM_DUONG 105
#define ID_THONG_KE 106
#define ID_THOAT 107

HWND hLatDi, hLonDi, hLatDen, hLonDen;
HWND hKetQua;

Graph* pGraphGUI = nullptr;

// Doc so thuc tu o nhap lieu
bool docSoThucGUI(HWND hEdit, double& giaTri)
{
    char buffer[100];

    GetWindowTextA(hEdit, buffer, sizeof(buffer));

    char* end;
    giaTri = strtod(buffer, &end);

    if (buffer == end)
        return false;

    while (*end == ' ' || *end == '\t')
        end++;

    return *end == '\0';
}

// Xu ly cac nut bam tren giao dien
LRESULT CALLBACK GiaoDienProc(
    HWND hwnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        CreateWindowA(
            "STATIC",
            "CHUONG TRINH TIM DUONG DI NGAN NHAT",
            WS_CHILD | WS_VISIBLE | SS_CENTER,
            100, 20, 480, 35,
            hwnd, NULL, NULL, NULL
        );

        CreateWindowA(
            "STATIC", "DIEM XUAT PHAT",
            WS_CHILD | WS_VISIBLE,
            40, 85, 180, 25,
            hwnd, NULL, NULL, NULL
        );

        CreateWindowA(
            "STATIC", "Vi do:",
            WS_CHILD | WS_VISIBLE,
            40, 120, 70, 25,
            hwnd, NULL, NULL, NULL
        );

        hLatDi = CreateWindowA(
            "EDIT", "10.761183",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            110, 115, 180, 28,
            hwnd, (HMENU)ID_LAT_DI, NULL, NULL
        );

        CreateWindowA(
            "STATIC", "Kinh do:",
            WS_CHILD | WS_VISIBLE,
            320, 120, 70, 25,
            hwnd, NULL, NULL, NULL
        );

        hLonDi = CreateWindowA(
            "EDIT", "106.682475",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            390, 115, 180, 28,
            hwnd, (HMENU)ID_LON_DI, NULL, NULL
        );

        CreateWindowA(
            "STATIC", "DIEM DEN",
            WS_CHILD | WS_VISIBLE,
            40, 175, 180, 25,
            hwnd, NULL, NULL, NULL
        );

        CreateWindowA(
            "STATIC", "Vi do:",
            WS_CHILD | WS_VISIBLE,
            40, 210, 70, 25,
            hwnd, NULL, NULL, NULL
        );

        hLatDen = CreateWindowA(
            "EDIT", "10.772461",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            110, 205, 180, 28,
            hwnd, (HMENU)ID_LAT_DEN, NULL, NULL
        );

        CreateWindowA(
            "STATIC", "Kinh do:",
            WS_CHILD | WS_VISIBLE,
            320, 210, 70, 25,
            hwnd, NULL, NULL, NULL
        );

        hLonDen = CreateWindowA(
            "EDIT", "106.698056",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            390, 205, 180, 28,
            hwnd, (HMENU)ID_LON_DEN, NULL, NULL
        );

        CreateWindowA(
            "BUTTON", "TIM DUONG",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            40, 265, 160, 40,
            hwnd, (HMENU)ID_TIM_DUONG, NULL, NULL
        );

        CreateWindowA(
            "BUTTON", "THONG KE DO THI",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            220, 265, 160, 40,
            hwnd, (HMENU)ID_THONG_KE, NULL, NULL
        );

        CreateWindowA(
            "BUTTON", "THOAT",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            400, 265, 160, 40,
            hwnd, (HMENU)ID_THOAT, NULL, NULL
        );

        hKetQua = CreateWindowA(
            "EDIT",
            "Nhap toa do va nhan TIM DUONG de bat dau.",
            WS_CHILD | WS_VISIBLE | WS_BORDER |
            ES_MULTILINE |
            ES_AUTOVSCROLL |
            ES_READONLY |
            WS_VSCROLL,
            40, 330, 650, 200,
            hwnd, NULL, NULL, NULL
        );
    }
    case WM_SIZE:
    {
        int rong = LOWORD(lParam);
        int cao = HIWORD(lParam);

        if (hKetQua != NULL)
        {
            MoveWindow(
                hKetQua,
                40,
                330,
                rong - 80,
                cao - 370,
                TRUE
            );
        }

        return 0;
    }
    case WM_COMMAND:
    {
        int id = LOWORD(wParam);

        if (id == ID_TIM_DUONG)
        {
            double latDi, lonDi, latDen, lonDen;

            if (!docSoThucGUI(hLatDi, latDi) ||
                !docSoThucGUI(hLonDi, lonDi) ||
                !docSoThucGUI(hLatDen, latDen) ||
                !docSoThucGUI(hLonDen, lonDen))
            {
                MessageBoxA(
                    hwnd,
                    "Vui long nhap day du toa do hop le!",
                    "Thong bao",
                    MB_OK | MB_ICONWARNING
                );
                return 0;
            }

            if (latDi < -90 || latDi > 90 ||
                latDen < -90 || latDen > 90 ||
                lonDi < -180 || lonDi > 180 ||
                lonDen < -180 || lonDen > 180)
            {
                MessageBoxA(
                    hwnd,
                    "Vi do phai nam trong [-90, 90], kinh do trong [-180, 180]!",
                    "Toa do khong hop le",
                    MB_OK | MB_ICONWARNING
                );
                return 0;
            }

            double kcDi, kcDen;

            int nodeDi = timNodeGanNhat(
                *pGraphGUI, latDi, lonDi, kcDi
            );

            int nodeDen = timNodeGanNhat(
                *pGraphGUI, latDen, lonDen, kcDen
            );

            if (nodeDi == -1 || nodeDen == -1)
            {
                SetWindowTextA(
                    hKetQua,
                    "Khong tim thay node OSM phu hop!"
                );
                return 0;
            }

            ShortestPathResult ketQua =
                pGraphGUI->dijkstra(nodeDi, nodeDen);

            if (!ketQua.found)
            {
                SetWindowTextA(
                    hKetQua,
                    "Khong tim thay duong di giua hai dia diem!"
                );
                return 0;
            }

            // Xuat ban do bang ham da co trong Graph.h
            xuatBanDoHTML(
                *pGraphGUI,
                ketQua,
                "ban_do.html"
            );

            ShellExecuteA(
                NULL,
                "open",
                "ban_do.html",
                NULL,
                NULL,
                SW_SHOWNORMAL
            );

            char ketQuaText[1000];

            sprintf_s(
                ketQuaText,
                sizeof(ketQuaText),
                "TIM DUONG THANH CONG!\n\n"
                "Node xuat phat: %d\n"
                "Node dich: %d\n"
                "So node tren lo trinh: %d\n"
                "Tong khoang cach: %.2f m (%.2f km)\n"
                "Thoi gian uoc tinh: %.1f phut\n"
                "Khoang cach tu diem nhap den node gan nhat: %.2f m / %.2f m\n"
                "Ban do da duoc mo tren trinh duyet.",
                nodeDi,
                nodeDen,
                (int)ketQua.path.size(),
                ketQua.distance,
                ketQua.distance / 1000.0,
                (ketQua.distance / 1000.0) / 30.0 * 60.0,
                kcDi,
                kcDen
            );

            SetWindowTextA(hKetQua, ketQuaText);

            return 0;
        }

        if (id == ID_THONG_KE)
        {
            char thongKe[500];

            sprintf_s(
                thongKe,
                sizeof(thongKe),
                "THONG KE DO THI OSM\n\n"
                "Tong so dinh: %d\n"
                "Tong so cung: %d\n"
                "Thanh phan lien thong lon nhat: %d",
                pGraphGUI->getVertexCount(),
                pGraphGUI->getArcCount(),
                pGraphGUI->getLargestConnectedComponentCached()
            );

            SetWindowTextA(hKetQua, thongKe);

            return 0;
        }

        if (id == ID_THOAT)
        {
            DestroyWindow(hwnd);
            return 0;
        }

        break;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// Ham khoi dong giao dien Windows
void moGiaoDienWindows(Graph& g)
{
    pGraphGUI = &g;

    HINSTANCE hInstance = GetModuleHandleA(NULL);

    const char CLASS_NAME[] = "GiaoDienTimDuong";

    WNDCLASSA wc = {};

    wc.lpfnWndProc = GiaoDienProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(
        0,
        CLASS_NAME,
        "TIM DUONG DI NGAN NHAT - OPENSTREETMAP",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        760,
        620,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (hwnd == NULL)
    {
        MessageBoxA(
            NULL,
            "Khong the khoi tao giao dien!",
            "Loi",
            MB_OK | MB_ICONERROR
        );
        return;
    }

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg = {};

    while (GetMessageA(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    pGraphGUI = nullptr;
}


int main()
{
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    // ==========================================
    // 1. KHOI TAO VA DOC DU LIEU OSM (1 LAN DUY NHAT)
    // ==========================================

    cout << "===== KHOI TAO DO THI OSM =====" << endl;

    Graph gOSM;

    unordered_map<long long, int> viTriNode;

    docNodeOSM(gOSM, viTriNode);
    docVaTaoCanhOSM(gOSM, viTriNode);

    // Tinh va luu san cache thanh phan lien thong lon nhat
    gOSM.getLargestConnectedComponentCached();

    vector<DiaDiemMau> danhSachMau = {
        { "Truong DH Su pham TP.HCM (CS1 - 280 An Duong Vuong)", 10.761183, 106.682475 },
        { "Cho Ben Thanh", 10.772461, 106.698056 },
        { "Dinh Doc Lap", 10.777005, 106.695534 },
        { "Nha tho Duc Ba Sai Gon", 10.779785, 106.699018 }
    };

    // ==========================================
    // 2. MENU GIAO DIEN CHINH
    // ==========================================

    int chon = -1;
    do
    {
        cout << "\n==========================================" << endl;
        cout << "   CHUONG TRINH TIM DUONG DI NGAN NHAT    " << endl;
        cout << "==========================================" << endl;
        cout << "1. Tim duong theo dia chi (Nominatim API)" << endl;
        cout << "2. Tim duong theo toa do GPS (Vi do, Kinh do)" << endl;
        cout << "3. Chon nhanh tu danh sach dia diem mau" << endl;
        cout << "4. Tim dia diem theo tu khoa trong file OSM" << endl;
        cout << "5. Xem thong ke do thi OSM" << endl;
        cout << "6. Chay kiem thu do thi mau & duong 1 chieu" << endl;
        cout << "7. Mo giao dien Windows" << endl;
        cout << "0. Thoat chuong trinh" << endl;
        cout << "==========================================" << endl;

        chon = nhapSoNguyen("Nhap lua chon cua ban: ");

        if (chon == 1)
        {
            cout << "\n===== NHAP DIA CHI =====" << endl;
            string diaChiXuatPhat = nhapChuoiKhongRong("Nhap dia chi xuat phat: ");
            string diaChiDich = nhapChuoiKhongRong("Nhap dia chi dich: ");

            double latXuatPhat, lonXuatPhat;
            double latDich, lonDich;

            cout << "\n===== TIM TOA DO DIA CHI =====" << endl;

            if (!timToaDo(diaChiXuatPhat, latXuatPhat, lonXuatPhat))
            {
                cout << "Khong tim thay dia chi xuat phat!" << endl;
                continue;
            }

            cout << "Da tim thay toa do xuat phat!" << endl;
            cout << "Vi do: " << latXuatPhat << endl;
            cout << "Kinh do: " << lonXuatPhat << endl;

            // Cho it nhat 1 giay truoc khi gui yeu cau tiep theo
            Sleep(1100);

            if (!timToaDo(diaChiDich, latDich, lonDich))
            {
                cout << "Khong tim thay dia chi dich!" << endl;
                continue;
            }

            cout << "\nDa tim thay toa do dich!" << endl;
            cout << "Vi do: " << latDich << endl;
            cout << "Kinh do: " << lonDich << endl;

            thucHienTimDuong(gOSM, latXuatPhat, lonXuatPhat, latDich, lonDich);
        }
        else if (chon == 2)
        {
            cout << "\n===== NHAP TOA DO GPS =====" << endl;
            double latXuatPhat = nhapSoThuc("Nhap vi do xuat phat (lat): ");
            double lonXuatPhat = nhapSoThuc("Nhap kinh do xuat phat (lon): ");
            double latDich = nhapSoThuc("Nhap vi do dich (lat): ");
            double lonDich = nhapSoThuc("Nhap kinh do dich (lon): ");

            if (latXuatPhat < -90.0 || latXuatPhat > 90.0 ||
                latDich < -90.0 || latDich > 90.0 ||
                lonXuatPhat < -180.0 || lonXuatPhat > 180.0 ||
                lonDich < -180.0 || lonDich > 180.0)
            {
                cout << "Toa do khong hop le (Vi do trong [-90, 90], Kinh do trong [-180, 180])!" << endl;
                continue;
            }

            thucHienTimDuong(gOSM, latXuatPhat, lonXuatPhat, latDich, lonDich);
        }
        else if (chon == 3)
        {
            cout << "\n===== DANH SACH DIA DIEM MAU =====" << endl;
            for (int i = 0; i < (int)danhSachMau.size(); i++)
            {
                cout << i + 1 << ". " << danhSachMau[i].ten
                    << " (" << danhSachMau[i].lat << ", " << danhSachMau[i].lon << ")" << endl;
            }

            int idxDau = nhapSoNguyen("Chon so thu tu diem xuat phat: ");
            int idxCuoi = nhapSoNguyen("Chon so thu tu diem dich: ");

            if (idxDau < 1 || idxDau >(int)danhSachMau.size() ||
                idxCuoi < 1 || idxCuoi >(int)danhSachMau.size())
            {
                cout << "Lua chon dia diem khong hop le!" << endl;
                continue;
            }

            DiaDiemMau d1 = danhSachMau[idxDau - 1];
            DiaDiemMau d2 = danhSachMau[idxCuoi - 1];

            cout << "\nXuat phat: " << d1.ten << endl;
            cout << "Dich den: " << d2.ten << endl;

            thucHienTimDuong(gOSM, d1.lat, d1.lon, d2.lat, d2.lon);
        }
        else if (chon == 4)
        {
            cout << "\n===== TIM DIA DIEM TRONG FILE OSM =====" << endl;
            string kwDau = nhapChuoiKhongRong("Nhap tu khoa diem xuat phat (vi du: benh vien, cho, truong...): ");
            vector<DiaDiemOSM> dsDau = timDiaDiemTheoTuKhoaOSM(kwDau);

            if (dsDau.empty())
            {
                cout << "Khong tim thay dia diem nao phu hop trong ban_do.osm!" << endl;
                continue;
            }

            for (int i = 0; i < (int)dsDau.size(); i++)
            {
                cout << i + 1 << ". " << dsDau[i].ten
                    << " (" << dsDau[i].lat << ", " << dsDau[i].lon << ")" << endl;
            }
            int cDau = nhapSoNguyen("Chon so thu tu diem xuat phat: ");
            if (cDau < 1 || cDau >(int)dsDau.size())
            {
                cout << "Lua chon khong hop le!" << endl;
                continue;
            }

            string kwCuoi = nhapChuoiKhongRong("Nhap tu khoa diem dich: ");
            vector<DiaDiemOSM> dsCuoi = timDiaDiemTheoTuKhoaOSM(kwCuoi);

            if (dsCuoi.empty())
            {
                cout << "Khong tim thay dia diem nao phu hop trong ban_do.osm!" << endl;
                continue;
            }

            for (int i = 0; i < (int)dsCuoi.size(); i++)
            {
                cout << i + 1 << ". " << dsCuoi[i].ten
                    << " (" << dsCuoi[i].lat << ", " << dsCuoi[i].lon << ")" << endl;
            }
            int cCuoi = nhapSoNguyen("Chon so thu tu diem dich: ");
            if (cCuoi < 1 || cCuoi >(int)dsCuoi.size())
            {
                cout << "Lua chon khong hop le!" << endl;
                continue;
            }

            cout << "\nXuat phat: " << dsDau[cDau - 1].ten << endl;
            cout << "Dich den: " << dsCuoi[cCuoi - 1].ten << endl;

            thucHienTimDuong(gOSM, dsDau[cDau - 1].lat, dsDau[cDau - 1].lon,
                dsCuoi[cCuoi - 1].lat, dsCuoi[cCuoi - 1].lon);
        }
        else if (chon == 5)
        {
            hienThiThongKeOSM(gOSM);
        }
        else if (chon == 6)
        {
            kiemThuDoThiMau();
        }
        else if (chon == 7)
        {
            moGiaoDienWindows(gOSM);
}
        else if (chon == 0)
        {
            cout << "\n===== KET THUC CHUONG TRINH =====" << endl;
        }
        else
        {
            cout << "Lua chon khong hop le! Vui long chon tu 0 den 7." << endl;
        }

    } while (chon != 0);

    return 0;
}