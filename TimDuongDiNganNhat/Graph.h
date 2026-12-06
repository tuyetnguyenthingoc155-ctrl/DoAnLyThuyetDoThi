#ifndef GRAPH_H
#define GRAPH_H

#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <limits>
#include <algorithm>
#include <functional>
#include <utility>
#include <iomanip>
#include <shellapi.h>
#include <fstream>
#include <sstream>
#include <cmath>

using namespace std;

// Cau truc dinh cua do thi
struct Vertex
{
    long long id;
    string name;
    double latitude;
    double longitude;
};

// Cau truc canh cua do thi
struct Edge
{
    int destination;
    double distance;
    string streetName;
};

// Cau truc luu ket qua duong di ngan nhat
struct ShortestPathResult
{
    bool found;
    double distance;
    vector<int> path;
};

// Lop quan ly do thi
class Graph
{
private:
    // Danh sach cac dinh
    vector<Vertex> vertices;

    // Danh sach ke cua cac dinh
    vector<vector<Edge>> adj;

    // Bien luu cache so dinh thanh phan lien thong lon nhat
    mutable int cachedLargestCC = -1;

public:
    // Lay ten dinh theo chi so
    string getVertexName(int index)
    {
        return vertices[index].name;
    }

    // Lay vi do cua dinh
    double getLatitude(int index) const
    {
        return vertices[index].latitude;
    }

    // Lay kinh do cua dinh
    double getLongitude(int index) const
    {
        return vertices[index].longitude;
    }

    // Them mot dinh vao do thi
    void addVertex(long long id, string name,
        double latitude = 0.0,
        double longitude = 0.0)
    {
        Vertex v;
        v.id = id;
        v.name = name;
        v.latitude = latitude;
        v.longitude = longitude;

        vertices.push_back(v);
        adj.push_back(vector<Edge>());
        cachedLargestCC = -1;
    }

    // Them mot canh vao do thi
    void addEdge(int u, int v, double distance, bool oneWay = false, string streetName = "")
    {
        // Kiem tra chi so dinh
        if (u < 0 || u >= vertices.size() ||
            v < 0 || v >= vertices.size())
        {
            cout << "Chi so dinh khong hop le!" << endl;
            return;
        }

        // Them duong di tu u den v
        adj[u].push_back({ v, distance, streetName });

        // Neu la duong hai chieu thi them chieu nguoc lai
        if (!oneWay)
        {
            adj[v].push_back({ u, distance, streetName });
        }

        cachedLargestCC = -1;
    }

    // Lay ten con duong noi giua hai dinh u va v
    string getEdgeStreetName(int u, int v) const
    {
        if (u < 0 || u >= (int)adj.size())
            return "";

        for (size_t i = 0; i < adj[u].size(); i++)
        {
            if (adj[u][i].destination == v && !adj[u][i].streetName.empty())
            {
                return adj[u][i].streetName;
            }
        }
        return "";
    }

    // Hien thi danh sach ke cua do thi
    void displayGraph()
    {
        cout << "\n===== DANH SACH CAC CON DUONG =====\n";

        for (int i = 0; i < vertices.size(); i++)
        {
            cout << vertices[i].name << " : ";

            for (int j = 0; j < adj[i].size(); j++)
            {
                int destination = adj[i][j].destination;
                double distance = adj[i][j].distance;

                cout << vertices[destination].name
                    << " (" << distance << " km) ";
            }

            cout << endl;
        }
    }

    // Tim duong di ngan nhat bang thuat toan Dijkstra
    ShortestPathResult dijkstra(int start, int finish)
    {
        int n = vertices.size();

        ShortestPathResult result;
        result.found = false;
        result.distance = 0;

        // Kiem tra chi so dinh
        if (start < 0 || start >= n || finish < 0 || finish >= n)
            return result;

        vector<double> dist(n, numeric_limits<double>::infinity());
        vector<int> previous(n, -1);

        priority_queue<
            pair<double, int>,
            vector<pair<double, int>>,
            greater<pair<double, int>>
        > pq;

        dist[start] = 0;
        pq.push({ 0, start });

        while (!pq.empty())
        {
            double currentDist = pq.top().first;
            int u = pq.top().second;
            pq.pop();

            if (currentDist > dist[u])
                continue;

            for (int i = 0; i < adj[u].size(); i++)
            {
                int v = adj[u][i].destination;
                double weight = adj[u][i].distance;

                if (dist[u] + weight < dist[v])
                {
                    dist[v] = dist[u] + weight;
                    previous[v] = u;

                    pq.push({ dist[v], v });
                }
            }
        }

        // Kiem tra co tim thay duong di hay khong
        if (dist[finish] == numeric_limits<double>::infinity())
            return result;

        result.found = true;
        result.distance = dist[finish];

        // Truy vet duong di
        int current = finish;

        while (current != -1)
        {
            result.path.push_back(current);
            current = previous[current];
        }

        // Dao nguoc de duong di bat dau tu dinh xuat phat
        reverse(result.path.begin(), result.path.end());

        return result;
    }

    int getVertexCount() const
    {
        return vertices.size();
    }

    int getArcCount() const
    {
        int soCanh = 0;

        for (int i = 0; i < adj.size(); i++)
        {
            soCanh += adj[i].size();
        }

        return soCanh;
    }

    int getReachableVertexCount(int start) const
    {
        if (start < 0 || start >= vertices.size())
            return 0;

        vector<bool> visited(vertices.size(), false);
        queue<int> q;

        visited[start] = true;
        q.push(start);

        int count = 1;

        while (!q.empty())
        {
            int u = q.front();
            q.pop();

            for (int i = 0; i < adj[u].size(); i++)
            {
                int v = adj[u][i].destination;

                if (!visited[v])
                {
                    visited[v] = true;
                    q.push(v);
                    count++;
                }
            }
        }

        return count;
    }

    int getDegree(int index) const
    {
        if (index < 0 || index >= adj.size())
            return 0;

        return adj[index].size();
    }

    int getLargestConnectedComponent() const
    {
        vector<bool> visited(vertices.size(), false);
        int largest = 0;

        for (int i = 0; i < vertices.size(); i++)
        {
            if (visited[i] || adj[i].empty())
                continue;

            queue<int> q;
            q.push(i);
            visited[i] = true;

            int count = 1;

            while (!q.empty())
            {
                int u = q.front();
                q.pop();

                for (int j = 0; j < adj[u].size(); j++)
                {
                    int v = adj[u][j].destination;

                    if (!visited[v])
                    {
                        visited[v] = true;
                        q.push(v);
                        count++;
                    }
                }
            }

            if (count > largest)
                largest = count;
        }

        return largest;
    }

    // Phien ban co cache giup xem thong ke tuc thi
    int getLargestConnectedComponentCached() const
    {
        if (cachedLargestCC == -1)
        {
            cachedLargestCC = getLargestConnectedComponent();
        }
        return cachedLargestCC;
    }
};

// Ham ho tro tinh khoang cach Haversine de gom chang ten duong cho HTML
inline double tinhKhoangCachHTML(double lat1, double lon1, double lat2, double lon2)
{
    const double PI = 3.14159265358979323846;
    const double R = 6371000.0;

    lat1 = lat1 * PI / 180.0;
    lon1 = lon1 * PI / 180.0;
    lat2 = lat2 * PI / 180.0;
    lon2 = lon2 * PI / 180.0;

    double dLat = lat2 - lat1;
    double dLon = lon2 - lon1;

    double a = pow(sin(dLat / 2), 2) +
        cos(lat1) * cos(lat2) * pow(sin(dLon / 2), 2);
    double c = 2 * atan2(sqrt(a), sqrt(1 - a));

    return R * c;
}

// Ham tao chuoi HTML danh sach lo trinh chi tiet theo ten duong
inline string taoDanhSachLoTrinhHTML(const Graph& g, const ShortestPathResult& kq)
{
    if (!kq.found || kq.path.size() < 2)
        return "";

    ostringstream html;
    string duongHienTai = "";
    double quangDuongChang = 0.0;
    int buoc = 1;

    html << "<hr style='margin:8px 0; border:none; border-top:1px solid #ddd;' />";
    html << "<b>Lo trinh chi tiet:</b><ol style='margin:6px 0 0 18px; padding:0; max-height:220px; overflow-y:auto;'>";

    for (size_t i = 0; i + 1 < kq.path.size(); i++)
    {
        int u = kq.path[i];
        int v = kq.path[i + 1];

        double doan = tinhKhoangCachHTML(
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
            html << "<li>" << duongHienTai << " (";
            if (quangDuongChang >= 1000.0)
                html << fixed << setprecision(2) << (quangDuongChang / 1000.0) << " km";
            else
                html << fixed << setprecision(0) << quangDuongChang << " m";
            html << ")</li>";

            buoc++;
            duongHienTai = tenEdge;
            quangDuongChang = doan;
        }
    }

    html << "<li>" << duongHienTai << " (";
    if (quangDuongChang >= 1000.0)
        html << fixed << setprecision(2) << (quangDuongChang / 1000.0) << " km";
    else
        html << fixed << setprecision(0) << quangDuongChang << " m";
    html << ")</li></ol>";

    return html.str();
}

// Ham xuat ban do OpenStreetMap va lo trinh ra file HTML
inline void xuatBanDoHTML(const Graph& g, const ShortestPathResult& kq, const string& tenFile = "ban_do.html")
{
    if (!kq.found || kq.path.empty())
    {
        cout << "Khong co du lieu duong di de xuat ban do HTML!" << endl;
        return;
    }

    ofstream out(tenFile);
    if (!out.is_open())
    {
        cout << "Khong the tao file " << tenFile << endl;
        return;
    }

    out << fixed << setprecision(8);

    // Chuyen danh sach node thanh mang toa do JS: [[lat, lon], ...]
    string dsToaDo = "[";
    for (size_t i = 0; i < kq.path.size(); i++)
    {
        int node = kq.path[i];
        ostringstream oss;
        oss << fixed << setprecision(8) << "[" << g.getLatitude(node) << ", " << g.getLongitude(node) << "]";
        dsToaDo += oss.str();
        if (i + 1 < kq.path.size())
            dsToaDo += ", ";
    }
    dsToaDo += "]";

    int nodeDau = kq.path.front();
    int nodeCuoi = kq.path.back();
    double thoiGianPhut = (kq.distance / 1000.0) / 30.0 * 60.0;
    string htmlLoTrinh = taoDanhSachLoTrinhHTML(g, kq);

    out << R"(<!DOCTYPE html>
<html lang="vi">
<head>
    <meta charset="UTF-8" />
    <meta name="viewport" content="width=device-width, initial-scale=1.0" />
    <title>Ban do duong di ngan nhat - OpenStreetMap</title>
    <link rel="stylesheet" href="https://unpkg.com/leaflet@1.9.4/dist/leaflet.css" />
    <style>
        html, body, #map {
            height: 100%;
            width: 100%;
            margin: 0;
            padding: 0;
        }
        .info-box {
            position: absolute;
            top: 12px;
            right: 12px;
            z-index: 1000;
            max-width: 320px;
            background: rgba(255, 255, 255, 0.94);
            padding: 10px 14px;
            border-radius: 8px;
            box-shadow: 0 2px 8px rgba(0,0,0,0.2);
            font-family: Arial, sans-serif;
            font-size: 13px;
            line-height: 1.45;
        }
    </style>
</head>
<body>
    <div class="info-box">
        <b>Tong quang duong:</b> )" << fixed << setprecision(2) << kq.distance << R"( m ()"
        << fixed << setprecision(2) << (kq.distance / 1000.0) << R"( km)<br/>
        <b>Thoi gian uoc tinh (30 km/h):</b> ~)" << fixed << setprecision(1) << thoiGianPhut << R"( phut<br/>
        <b>So diem (node):</b> )" << kq.path.size()
        << htmlLoTrinh << R"(
    </div>
    <div id="map"></div>

    <script src="https://unpkg.com/leaflet@1.9.4/dist/leaflet.js"></script>
    <script>
        var routeCoords = )" << dsToaDo << R"(;

        var map = L.map('map').setView(routeCoords[0], 15);

        
        L.tileLayer('https://tile.openstreetmap.de/{z}/{x}/{y}.png', {
            maxZoom: 19,
            attribution: '&copy; OpenStreetMap contributors'
        }).addTo(map);

        var polyline = L.polyline(routeCoords, {
            color: '#e63946',
            weight: 5,
            opacity: 0.9
        }).addTo(map);

        L.marker([)" << g.getLatitude(nodeDau) << ", " << g.getLongitude(nodeDau) << R"(])
            .addTo(map)
            .bindPopup("<b>Diem xuat phat</b>")
            .openPopup();

        L.marker([)" << g.getLatitude(nodeCuoi) << ", " << g.getLongitude(nodeCuoi) << R"(])
            .addTo(map)
            .bindPopup("<b>Diem dich</b>");

        map.fitBounds(polyline.getBounds(), { padding: [30, 30] });
    </script>
</body>
</html>
)";

    out.close();
    cout << "Da xuat ban do truc quan ra file: " << tenFile << endl;
}

#endif