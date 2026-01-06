#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <utility>
#include <limits>
#include <fstream>
#include <sstream>
#include <queue>
#include <algorithm>
#include <windows.h>
#include <conio.h>     // for _getch()
#include <thread>      // spinner sleep
#include <chrono>

using namespace std;

// ---------------------- Simple Console UI Helpers (Windows) ----------------------
static HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

enum ConsoleColor {
    CC_Default = 7,
    CC_Header = 11,
    CC_Menu = 10,
    CC_Warning = 14,
    CC_Error = 12,
    CC_Info = 9,
    CC_Prompt = 15
};

void setColor(ConsoleColor c) {
    SetConsoleTextAttribute(hConsole, (WORD)c);
}

void clearScreen() {
    // Simple clear screen
    system("cls");
}

void drawHeader(const string& title) {
    clearScreen();
    setColor(CC_Header);
    cout << "============================================================\n";
    cout << "  " << title << "\n";
    cout << "============================================================\n\n";
    setColor(CC_Default);
}

void pressAnyKey() {
    setColor(CC_Info);
    cout << "\n(Press any key to continue...)";
    _getch();
    setColor(CC_Default);
}

string inputLine(const string& prompt) {
    setColor(CC_Prompt);
    cout << prompt;
    setColor(CC_Default);
    string s;
    getline(cin, s);
    return s;
}

int inputInt(const string& prompt, bool allowZero = false) {
    while (true) {
        string s = inputLine(prompt);
        try {
            int v = stoi(s);
            if (!allowZero && v == 0) {
                setColor(CC_Warning);
                cout << "Zero is not allowed. Try again.\n";
                setColor(CC_Default);
                continue;
            }
            return v;
        } catch (...) {
            setColor(CC_Error);
            cout << "Invalid number; please enter an integer.\n";
            setColor(CC_Default);
        }
    }
}

bool confirmPrompt(const string& msg) {
    setColor(CC_Warning);
    cout << msg << " (y/n): ";
    setColor(CC_Default);
    while (true) {
        int ch = _getch();
        if (ch == 'y' || ch == 'Y') { cout << 'y' << '\n'; return true; }
        if (ch == 'n' || ch == 'N') { cout << 'n' << '\n'; return false; }
    }
}

void spinnerWait(int ms = 700) {
    const char s[] = {'|', '/', '-', '\\'};
    int idx = 0;
    int steps = max(1, ms / 100);
    for (int i = 0; i < steps; ++i) {
        cout << "\rProcessing " << s[idx++] << flush;
        if (idx >= 4) idx = 0;
        Sleep(100); // Windows API
    }
    cout << "\r                 \r";
}



// ---------------------- Existing Domain Logic (mostly unchanged) ----------------------

struct Request {
    string cityName;
    string resourceType;
    int quantity;
    int priority;
    int requestID;
};

struct CompareRequest {
    bool operator()(const Request& a, const Request& b) {
        if (a.priority != b.priority) {
            return a.priority < b.priority;
        }
        return a.requestID > b.requestID;
    }
};

class ReliefCenter {
private:
    map<string, int> supplies;

public:
    ReliefCenter() {}

    void restockSupply(const string& supplyName, int quantity) {
        if (quantity <= 0) {
            setColor(CC_Warning);
            cout << "Warning: Quantity to restock must be positive." << endl;
            setColor(CC_Default);
            return;
        }
        supplies[supplyName] += quantity;
        setColor(CC_Info);
        cout << "📦 Restocked " << quantity << " units of " << supplyName << "." << endl;
        setColor(CC_Default);
    }

    bool distributeSupply(const string& supplyName, int quantity) {
        if (quantity <= 0) {
            setColor(CC_Error);
            cout << "Error: Quantity to distribute must be positive." << endl;
            setColor(CC_Default);
            return false;
        }

        if (supplies.count(supplyName) == 0 || supplies[supplyName] < quantity) {
            setColor(CC_Error);
            cout << "Error: Not enough " << supplyName << " available. Current: "
                 << (supplies.count(supplyName) ? supplies[supplyName] : 0) << endl;
            setColor(CC_Default);
            return false;
        }

        supplies[supplyName] -= quantity;
        setColor(CC_Info);
        cout << "🚚 Distributed " << quantity << " units of " << supplyName << "." << endl;
        setColor(CC_Default);

        if (supplies[supplyName] == 0) {
            supplies.erase(supplyName);
        }
        return true;
    }

    void printSupplies() const {
        if (supplies.empty()) {
            cout << "   (No supplies currently in stock)" << endl;
            return;
        }
        for (const auto& item : supplies) {
            cout << "   - " << item.first << ": " << item.second << " units" << endl;
        }
    }

    const map<string, int>& getSupplies() const {
        return supplies;
    }

    void setSupplies(const map<string, int>& loadedSupplies) {
        this->supplies = loadedSupplies;
    }
};

class DisasterNetwork {
private:
    map<int, vector<pair<int, int>>> adjList;
    map<string, int> cityIdMap;
    vector<string> cityNames;
    int nextCityId;
    map<int, ReliefCenter> reliefCenters;
    priority_queue<Request, vector<Request>, CompareRequest> resourceRequests;
    int nextRequestID;

    int getId(const string& cityName) const {
        auto it = cityIdMap.find(cityName);
        if (it != cityIdMap.end()) {
            return it->second;
        }
        return -1;
    }

    string getName(int cityId) const {
        if (cityId >= 0 && cityId < (int)cityNames.size()) {
            return cityNames[cityId];
        }
        return "Unknown";
    }

    bool isReliefCenter(int cityId) const {
        return reliefCenters.count(cityId);
    }

    pair<int, vector<int>> getPathAndDistance(int startId, int endId) {
        map<int, int> dist;
        map<int, int> parent;
        for (int i = 0; i < nextCityId; ++i) {
            dist[i] = numeric_limits<int>::max();
        }

        priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> pq;

        dist[startId] = 0;
        pq.push({0, startId});
        parent[startId] = -1;

        while (!pq.empty()) {
            int d = pq.top().first;
            int u = pq.top().second;
            pq.pop();

            if (d > dist[u]) {
                continue;
            }

            if (u == endId) {
                break;
            }

            for (const auto& edge : adjList[u]) {
                int v = edge.first;
                int weight = edge.second;
                if (dist[u] + weight < dist[v]) {
                    dist[v] = dist[u] + weight;
                    parent[v] = u;
                    pq.push({dist[v], v});
                }
            }
        }

        vector<int> path;
        if (dist[endId] == numeric_limits<int>::max()) {
            return {numeric_limits<int>::max(), path};
        }

        int curr = endId;
        while (curr != -1) {
            path.push_back(curr);
            curr = parent[curr];
        }
        reverse(path.begin(), path.end());
        return {dist[endId], path};
    }

public:
    DisasterNetwork() : nextCityId(0), nextRequestID(1) {}

    void addCity(const string& cityName) {
        if (cityIdMap.count(cityName)) {
            setColor(CC_Info);
            cout << "Info: City '" << cityName << "' already exists." << endl;
            setColor(CC_Default);
            return;
        }

        cityIdMap[cityName] = nextCityId;
        cityNames.push_back(cityName);
        adjList[nextCityId] = vector<pair<int, int>>();
        setColor(CC_Info);
        cout << "🏙  Added city: '" << cityName << "' (ID: " << nextCityId << ")" << endl;
        setColor(CC_Default);
        nextCityId++;
    }

    void addRoute(const string& city1Name, const string& city2Name, int distance) {
        int id1 = getId(city1Name);
        int id2 = getId(city2Name);

        if (id1 == -1) {
            setColor(CC_Error);
            cout << "Error: Cannot add route. City '" << city1Name << "' not found." << endl;
            setColor(CC_Default);
            return;
        }
        if (id2 == -1) {
            setColor(CC_Error);
            cout << "Error: Cannot add route. City '" << city2Name << "' not found." << endl;
            setColor(CC_Default);
            return;
        }
        if (distance <= 0) {
            setColor(CC_Error);
            cout << "Error: Distance must be positive." << endl;
            setColor(CC_Default);
            return;
        }

        adjList[id1].push_back(make_pair(id2, distance));
        adjList[id2].push_back(make_pair(id1, distance));

        setColor(CC_Info);
        cout << "🛣  Added route: " << city1Name << " <--> "
             << city2Name << " (Dist: " << distance << " km)" << endl;
        setColor(CC_Default);
    }

    void designateReliefCenter(const string& cityName) {
        int cityId = getId(cityName);
        if (cityId == -1) {
            setColor(CC_Error);
            cout << "Error: City '" << cityName << "' not found." << endl;
            setColor(CC_Default);
            return;
        }

        if (isReliefCenter(cityId)) {
            setColor(CC_Info);
            cout << "Info: '" << cityName << "' is already a relief center." << endl;
            setColor(CC_Default);
            return;
        }

        reliefCenters[cityId] = ReliefCenter();
        setColor(CC_Info);
        cout << "🏥 Designated '" << cityName << "' as a new Relief Center." << endl;
        setColor(CC_Default);
    }

    void restockReliefCenter(const string& cityName, const string& supplyName, int quantity) {
        int cityId = getId(cityName);
        if (cityId == -1) {
            setColor(CC_Error);
            cout << "Error: City '" << cityName << "' not found." << endl;
            setColor(CC_Default);
            return;
        }

        if (!isReliefCenter(cityId)) {
            setColor(CC_Error);
            cout << "Error: City '" << cityName << "' is not a designated Relief Center." << endl;
            setColor(CC_Default);
            return;
        }

        reliefCenters[cityId].restockSupply(supplyName, quantity);
    }

    void checkSupplies(const string& cityName) const {
        int cityId = getId(cityName);
        if (cityId == -1) {
            setColor(CC_Error);
            cout << "Error: City '" << cityName << "' not found." << endl;
            setColor(CC_Default);
            return;
        }

        if (!isReliefCenter(cityId)) {
            setColor(CC_Error);
            cout << "Error: City '" << cityName << "' is not a designated Relief Center." << endl;
            setColor(CC_Default);
            return;
        }

        cout << "\n--- Supplies at Relief Center: " << cityName << " ---" << endl;
        reliefCenters.at(cityId).printSupplies();
        cout << "------------------------------------------\n" << endl;
    }

    void distributeSupplies(const string& cityName, const string& supplyName, int quantity) {
        int cityId = getId(cityName);
        if (cityId == -1) {
            setColor(CC_Error);
            cout << "Error: City '" << cityName << "' not found." << endl;
            setColor(CC_Default);
            return;
        }

        if (!isReliefCenter(cityId)) {
            setColor(CC_Error);
            cout << "Error: City '" << cityName << "' is not a designated Relief Center." << endl;
            setColor(CC_Default);
            return;
        }

        cout << "\n--- Distribution from Relief Center: " << cityName << " ---" << endl;
        if (reliefCenters[cityId].distributeSupply(supplyName, quantity)) {
            setColor(CC_Info);
            cout << "Distribution successful." << endl;
            setColor(CC_Default);
        } else {
            setColor(CC_Error);
            cout << "Distribution failed due to insufficient stock." << endl;
            setColor(CC_Default);
        }
        cout << "------------------------------------------\n" << endl;
    }

    void raiseResourceRequest(const string& cityName, const string& resourceType, int quantity, int priority) {
        if (getId(cityName) == -1) {
            setColor(CC_Error);
            cout << "Error: Cannot raise request. City '" << cityName << "' not found." << endl;
            setColor(CC_Default);
            return;
        }
        if (quantity <= 0) {
            setColor(CC_Error);
            cout << "Error: Request quantity must be positive." << endl;
            setColor(CC_Default);
            return;
        }

        Request newRequest = {cityName, resourceType, quantity, priority, nextRequestID++};
        resourceRequests.push(newRequest);

        setColor(CC_Info);
        cout << "📢 NEW REQUEST (Priority: " << priority << ", ID: " << newRequest.requestID << "): "
             << quantity << " units of '" << resourceType
             << "' raised by '" << cityName << "'." << endl;
        setColor(CC_Default);
        cout << "Queue Size: " << resourceRequests.size() << endl;
    }

    void viewNextRequest() const {
        if (resourceRequests.empty()) {
            setColor(CC_Info);
            cout << "✅ Request queue is currently empty." << endl;
            setColor(CC_Default);
            return;
        }
        const Request& next = resourceRequests.top();
        cout << "\n--- NEXT PENDING REQUEST (Queue Top) ---" << endl;
        cout << "City: " << next.cityName << endl;
        cout << "Resource: " << next.resourceType << endl;
        cout << "Quantity: " << next.quantity << endl;
        cout << "Priority: " << next.priority << endl;
        cout << "Request ID: " << next.requestID << endl;
        cout << "------------------------------------------" << endl;
    }

    void processNextRequest() {
        if (resourceRequests.empty()) {
            setColor(CC_Info);
            cout << "✅ Cannot process. Request queue is currently empty." << endl;
            setColor(CC_Default);
            return;
        }

        const Request request = resourceRequests.top();
        int targetCityId = getId(request.cityName);

        if (targetCityId == -1) {
            setColor(CC_Error);
            cout << "Error: City '" << request.cityName << "' for request ID " << request.requestID << " no longer exists." << endl;
            setColor(CC_Default);
            resourceRequests.pop();
            cout << "Invalid request removed from queue." << endl;
            return;
        }

        if (reliefCenters.empty()) {
            setColor(CC_Error);
            cout << "Error: Cannot process request. No relief centers are designated in the network." << endl;
            setColor(CC_Default);
            cout << "Request kept in queue for future processing." << endl;
            return;
        }

        int minDistance = numeric_limits<int>::max();
        int bestCenterId = -1;
        vector<int> bestPath;

        cout << "\n--- PROCESSING REQUEST (ID: " << request.requestID << ") ---" << endl;
        cout << "Finding nearest center with " << request.quantity
             << " units of '" << request.resourceType << "' for '" << request.cityName << "'." << endl;

        spinnerWait(700);

        for (const auto& centerPair : reliefCenters) {
            int currentCenterId = centerPair.first;
            const ReliefCenter& center = centerPair.second;

            const auto& supplies = center.getSupplies();
            if (supplies.count(request.resourceType) && supplies.at(request.resourceType) >= request.quantity) {
                pair<int, vector<int>> pathInfo = getPathAndDistance(currentCenterId, targetCityId);
                int currentDistance = pathInfo.first;

                if (currentDistance != numeric_limits<int>::max() && currentDistance < minDistance) {
                    minDistance = currentDistance;
                    bestCenterId = currentCenterId;
                    bestPath = pathInfo.second;
                }
            }
        }

        if (bestCenterId == -1) {
            setColor(CC_Error);
            cout << "❌ FAILURE: No relief center has " << request.quantity
                 << " units of '" << request.resourceType << "' or no path was found." << endl;
            setColor(CC_Default);
            cout << "Request kept in queue. Try again after restocking or updating routes." << endl;
            cout << "------------------------------------------" << endl;
            return;
        }

        setColor(CC_Info);
        cout << "✅ SUCCESS: Best Relief Center found: '" << getName(bestCenterId) << "'." << endl;
        setColor(CC_Default);
        cout << "Shortest Distance: " << minDistance << " km." << endl;
        cout << "Delivery Path: ";
        for (size_t i = 0; i < bestPath.size(); ++i) {
            cout << getName(bestPath[i]) << (i == bestPath.size() - 1 ? "" : " -> ");
        }
        cout << endl;

        cout << "Dispatching resources from " << getName(bestCenterId) << "..." << endl;
        spinnerWait(700);
        reliefCenters[bestCenterId].distributeSupply(request.resourceType, request.quantity);

        resourceRequests.pop();
        cout << "Request processed and removed from queue." << endl;
        cout << "New Queue Size: " << resourceRequests.size() << endl;
        cout << "------------------------------------------" << endl;
    }

    void findAndPrintShortestPath(const string& city1Name, const string& city2Name) {
        int id1 = getId(city1Name);
        int id2 = getId(city2Name);

        if (id1 == -1) {
            setColor(CC_Error);
            cout << "Error: City '" << city1Name << "' not found." << endl;
            setColor(CC_Default);
            return;
        }
        if (id2 == -1) {
            setColor(CC_Error);
            cout << "Error: City '" << city2Name << "' not found." << endl;
            setColor(CC_Default);
            return;
        }

        pair<int, vector<int>> pathInfo = getPathAndDistance(id1, id2);
        int distance = pathInfo.first;
        vector<int> path = pathInfo.second;

        cout << "\n--- SHORTEST PATH CALCULATION ---" << endl;
        cout << "From: " << city1Name << endl;
        cout << "To:   " << city2Name << endl;

        if (distance == numeric_limits<int>::max()) {
            cout << "Result: No path found." << endl;
        } else {
            cout << "Total Distance: " << distance << " km." << endl;
            cout << "Path: ";
            for (size_t i = 0; i < path.size(); ++i) {
                cout << getName(path[i]) << (i == path.size() - 1 ? "" : " -> ");
            }
            cout << endl;
        }
        cout << "-----------------------------------" << endl;
    }

    void printNetwork() {
        cout << "\n--- 🗺  DISASTER AREA NETWORK ---" << endl;
        if (nextCityId == 0) {
            cout << "Network is empty. Add cities and routes." << endl;
            cout << "-----------------------------------\n" << endl;
            return;
        }

        for (int i = 0; i < nextCityId; ++i) {
            string currentCityName = getName(i);

            string type = isReliefCenter(i) ? " [RELIEF CENTER 🏥]" : "";
            cout << "📍 " << currentCityName << type << " (ID: " << i << ") is connected to:" << endl;

            if (adjList[i].empty()) {
                cout << "    (No routes)" << endl;
            } else {
                for (const auto& neighborPair : adjList[i]) {
                    int neighborId = neighborPair.first;
                    int distance = neighborPair.second;
                    string neighborName = getName(neighborId);

                    cout << "    -> " << neighborName << " (ID: " << neighborId
                         << ") - " << distance << " km away" << endl;
                }
            }
        }
        cout << "--- PENDING REQUESTS: " << resourceRequests.size() << " ---" << endl;
        cout << "-----------------------------------\n" << endl;
    }

    void saveNetworkToFile(const string& filename) {
        ofstream outFile(filename);

        if (!outFile.is_open()) {
            setColor(CC_Error);
            cerr << "Error: Could not open file '" << filename << "' for writing." << endl;
            setColor(CC_Default);
            return;
        }

        outFile << "[Cities]" << endl;
        for (const string& cityName : cityNames) {
            outFile << cityName << endl;
        }

        outFile << "[ReliefCenters]" << endl;
        for (const auto& pair : reliefCenters) {
            int cityId = pair.first;
            string cityName = getName(cityId);
            const ReliefCenter& center = pair.second;

            outFile << cityName;

            for (const auto& supplyPair : center.getSupplies()) {
                outFile << "|" << supplyPair.first << ":" << supplyPair.second;
            }
            outFile << endl;
        }

        outFile << "[Routes]" << endl;
        for (const auto& pair : adjList) {
            int cityId = pair.first;
            string cityName = getName(cityId);

            for (const auto& neighbor : pair.second) {
                int neighborId = neighbor.first;
                int distance = neighbor.second;

                if (cityId < neighborId) {
                    string neighborName = getName(neighborId);
                    outFile << cityName << "," << neighborName << "," << distance << endl;
                }
            }
        }

        outFile << "[NextRequestID]" << endl;
        outFile << nextRequestID << endl;

        outFile << "[Requests]" << endl;
        priority_queue<Request, vector<Request>, CompareRequest> tempQueue = resourceRequests;
        while (!tempQueue.empty()) {
            const Request& req = tempQueue.top();
            outFile << req.cityName << "," << req.resourceType << "," << req.quantity
                    << "," << req.priority << "," << req.requestID << endl;
            tempQueue.pop();
        }

        outFile.close();
        setColor(CC_Info);
        cout << "\n💾 Network successfully saved to '" << filename << "'" << endl;
        setColor(CC_Default);
    }

    void loadNetworkFromFile(const string& filename) {
        ifstream inFile(filename);

        if (!inFile.is_open()) {
            setColor(CC_Error);
            cerr << "Error: Could not open file '" << filename << "' for reading." << endl;
            setColor(CC_Default);
            return;
        }

        adjList.clear();
        cityIdMap.clear();
        cityNames.clear();
        reliefCenters.clear();
        while (!resourceRequests.empty()) resourceRequests.pop();
        nextRequestID = 1;

        setColor(CC_Info);
        cout << "\n🔄 Loading network from '" << filename << "'..." << endl;
        setColor(CC_Default);

        string line;
        string currentSection = "None";

        while (getline(inFile, line)) {
            if (line.empty()) continue;

            if (line == "[Cities]") {
                currentSection = "Cities";
                continue;
            } else if (line == "[ReliefCenters]") {
                currentSection = "ReliefCenters";
                continue;
            } else if (line == "[Routes]") {
                currentSection = "Routes";
                continue;
            } else if (line == "[NextRequestID]") {
                currentSection = "NextRequestID";
                continue;
            } else if (line == "[Requests]") {
                currentSection = "Requests";
                continue;
            }

            if (currentSection == "Cities") {
                addCity(line);
            } else if (currentSection == "ReliefCenters") {
                stringstream ss(line);
                string segment;
                map<string, int> loadedSupplies;
                string cityName;

                if (getline(ss, segment, '|')) {
                    cityName = segment;
                }

                while (getline(ss, segment, '|')) {
                    size_t colonPos = segment.find(':');
                    if (colonPos != string::npos) {
                        string supplyName = segment.substr(0, colonPos);
                        string qtyStr = segment.substr(colonPos + 1);
                        try {
                            loadedSupplies[supplyName] = stoi(qtyStr);
                        } catch (const exception& e) {
                            cerr << "Error parsing supply quantity: " << qtyStr << ". Skipped." << endl;
                        }
                    }
                }

                int cityId = getId(cityName);
                if (cityId != -1) {
                    reliefCenters[cityId] = ReliefCenter();
                    reliefCenters[cityId].setSupplies(loadedSupplies);
                    setColor(CC_Info);
                    cout << "🏥 Loaded Relief Center: '" << cityName << "' with " << loadedSupplies.size() << " supply types." << endl;
                    setColor(CC_Default);
                } else {
                    cerr << "Error: Cannot designate '" << cityName << "' as Relief Center, city not found." << endl;
                }

            } else if (currentSection == "Routes") {
                stringstream ss(line);
                string city1, city2, distStr;

                if (getline(ss, city1, ',') &&
                    getline(ss, city2, ',') &&
                    getline(ss, distStr)) 
                {
                    try {
                        int distance = stoi(distStr);
                        addRoute(city1, city2, distance);
                    } catch (const exception& e) {
                        cerr << "Error parsing route: Invalid distance '"
                             << distStr << "'. Line skipped." << endl;
                    }
                }
            } else if (currentSection == "NextRequestID") {
                try {
                    nextRequestID = stoi(line);
                } catch (const exception& e) {
                    cerr << "Error parsing NextRequestID: " << line << ". Resetting to 1." << endl;
                    nextRequestID = 1;
                }
            } else if (currentSection == "Requests") {
                stringstream ss(line);
                string cityName, resourceType, qtyStr, prioStr, idStr;

                if (getline(ss, cityName, ',') &&
                    getline(ss, resourceType, ',') &&
                    getline(ss, qtyStr, ',') &&
                    getline(ss, prioStr, ',') &&
                    getline(ss, idStr)) 
                {
                    try {
                        int quantity = stoi(qtyStr);
                        int priority = stoi(prioStr);
                        int requestID = stoi(idStr);
                        Request newReq = {cityName, resourceType, quantity, priority, requestID};
                        resourceRequests.push(newReq);
                    } catch (const exception& e) {
                        cerr << "Error parsing request: " << line << ". Line skipped." << endl;
                    }
                }
            }
        }

        inFile.close();
        setColor(CC_Info);
        cout << "✅ Network loaded successfully. " << resourceRequests.size() << " requests re-queued." << endl;
        setColor(CC_Default);
    }
};

// ---------------------- UI-driven main (uses helpers) ----------------------

int main() {
    // Ensure UTF-8 output for emoji/characters
    SetConsoleOutputCP(CP_UTF8);
    DisasterNetwork network;
    int choice = -1;

    while (true) {
        drawHeader("DISASTER RELIEF RESOURCE ALLOCATOR");
        setColor(CC_Menu);
        cout << " 1. Add a new City\n";
        cout << " 2. Add a new Route\n";
        cout << " 3. Print the entire Network\n\n";
        cout << " --- Relief Center Management ---\n";
        cout << " 6. Designate City as Relief Center\n";
        cout << " 7. Restock Supplies at Center\n";
        cout << " 8. Check Supplies at Center\n";
        cout << " --- Resource Request Handling ---\n";
        cout << "9. Raise a Resource Request\n";
        cout << "10. View Next Pending Request\n";
        cout << "11. Process Next Pending Request\n";
        cout << "12. Find Shortest Path (Utility)\n\n";
        cout << " --- File Management ---\n";
        cout << " 4. Save Network to File\n";
        cout << " 5. Load Network from File\n\n";
        cout << " 0. Exit\n";
        setColor(CC_Default);

        int rawChoice = inputInt("Enter your choice: ", true);
        choice = rawChoice;

        switch (choice) {
            case 1: {
                string cityName = inputLine("Enter the name of the new city: ");
                if (!cityName.empty()) {
                    network.addCity(cityName);
                } else {
                    setColor(CC_Error);
                    cout << "City name cannot be empty." << endl;
                    setColor(CC_Default);
                }
                pressAnyKey();
                break;
            }
            case 2: {
                string city1 = inputLine("Enter name of the first city: ");
                string city2 = inputLine("Enter name of the second city: ");
                int distance = inputInt("Enter the distance (km): ");
                if (!city1.empty() && !city2.empty()) {
                    network.addRoute(city1, city2, distance);
                } else {
                    setColor(CC_Error);
                    cout << "City names cannot be empty." << endl;
                    setColor(CC_Default);
                }
                pressAnyKey();
                break;
            }
            case 3: {
                drawHeader("NETWORK OVERVIEW");
                network.printNetwork();
                pressAnyKey();
                break;
            }
            case 6: {
                string cityName = inputLine("Enter name of the city to designate as a Relief Center: ");
                if (!cityName.empty()) {
                    network.designateReliefCenter(cityName);
                } else {
                    setColor(CC_Error);
                    cout << "City name cannot be empty." << endl;
                    setColor(CC_Default);
                }
                pressAnyKey();
                break;
            }
            case 7: {
                string cityName = inputLine("Enter name of the Relief Center city: ");
                string supplyName = inputLine("Enter supply name (e.g., Food, Water, Medicine): ");
                int quantity = inputInt("Enter quantity to restock: ");
                if (!cityName.empty() && !supplyName.empty()) {
                    network.restockReliefCenter(cityName, supplyName, quantity);
                } else {
                    setColor(CC_Error);
                    cout << "City and supply names cannot be empty." << endl;
                    setColor(CC_Default);
                }
                pressAnyKey();
                break;
            }
            case 8: {
                string cityName = inputLine("Enter name of the Relief Center city to check supplies: ");
                if (!cityName.empty()) {
                    network.checkSupplies(cityName);
                } else {
                    setColor(CC_Error);
                    cout << "City name cannot be empty." << endl;
                    setColor(CC_Default);
                }
                pressAnyKey();
                break;
            }
            
            case 9: {
                string cityName = inputLine("Enter name of the affected City: ");
                string resourceType = inputLine("Enter Resource Type requested (e.g., Food, Water): ");
                int quantity = inputInt("Enter Quantity requested: ");
                int priority = inputInt("Enter Priority (e.g., 5=High, 1=Low): ");
                if (!cityName.empty() && !resourceType.empty()) {
                    network.raiseResourceRequest(cityName, resourceType, quantity, priority);
                } else {
                    setColor(CC_Error);
                    cout << "City and resource names cannot be empty." << endl;
                    setColor(CC_Default);
                }
                pressAnyKey();
                break;
            }
            case 10: {
                network.viewNextRequest();
                pressAnyKey();
                break;
            }
            case 11: {
                network.processNextRequest();
                pressAnyKey();
                break;
            }
            case 12: {
                string city1 = inputLine("Enter name of the starting city: ");
                string city2 = inputLine("Enter name of the destination city: ");
                if (!city1.empty() && !city2.empty()) {
                    network.findAndPrintShortestPath(city1, city2);
                } else {
                    setColor(CC_Error);
                    cout << "City names cannot be empty." << endl;
                    setColor(CC_Default);
                }
                pressAnyKey();
                break;
            }
            case 4: {
                string filename = inputLine("Enter filename to save (e.g., network.txt): ");
                if (!filename.empty()) {
                    network.saveNetworkToFile(filename);
                } else {
                    setColor(CC_Error);
                    cout << "Filename cannot be empty." << endl;
                    setColor(CC_Default);
                }
                pressAnyKey();
                break;
            }
            case 5: {
                string filename = inputLine("Enter filename to load (e.g., network.txt): ");
                if (!filename.empty()) {
                    network.loadNetworkFromFile(filename);
                } else {
                    setColor(CC_Error);
                    cout << "Filename cannot be empty." << endl;
                    setColor(CC_Default);
                }
                pressAnyKey();
                break;
            }
            case 0: {
                if (confirmPrompt("Are you sure you want to exit?")) {
                    setColor(CC_Info);
                    cout << "Exiting program. Goodbye!" << endl;
                    setColor(CC_Default);
                    break;
                } else {
                    continue;
                }
            }
            default: {
                setColor(CC_Error);
                cout << "Invalid choice. Please select from the menu options." << endl;
                setColor(CC_Default);
                pressAnyKey();
                break;
            }
        }

        if (choice == 0) break;
    }

    return 0;
}