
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

using namespace std;

// Cau truc dinh cua do thi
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

public:
    // Lay ten dinh theo chi so
    string getVertexName(int index)
    {
        return vertices[index].name;
    }

    // Lay vi do cua dinh
    double getLatitude(int index)
    {
        return vertices[index].latitude;
    }

    // Lay kinh do cua dinh
    double getLongitude(int index)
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
    }

    // Them mot canh vao do thi

// Them mot canh vao do thi
    void addEdge(int u, int v, double distance, bool oneWay = false)
    {
        // Kiem tra chi so dinh
        if (u < 0 || u >= vertices.size() ||
            v < 0 || v >= vertices.size())
        {
            cout << "Chi so dinh khong hop le!" << endl;
            return;
        }

        // Them duong di tu u den v
        adj[u].push_back({ v, distance });

        // Neu la duong hai chieu thi them chieu nguoc lai
        if (!oneWay)
        {
            adj[v].push_back({ u, distance });
        }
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
};

#endif
