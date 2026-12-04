#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cctype>
using namespace std;

struct record {
    int flightID = 0, departure = 0, arrival = 0, ETA = 0, duration = 0,
        price = 0, priorityscore = 0, delayedminutes = 0;
    string source, destination, status;
    bool inQueue = false;   // CHANGED (1 file): marks flights that are in the runway queue, saved in Airport.txt
    record* right = nullptr, * left = nullptr;
};
string file = "Airport.txt";

class Runway_management_system;

bool equalsIgnoreCase(const string& a, const string& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (int i = 0; i < a.size(); i++) {
        if (tolower(a[i]) != tolower(b[i])) {
            return false;
        }
    }
    return true;
}

bool inputTime(string label, int& time) {
    int hour, minute;

    cout << "Enter " << label << " hour (0-23): ";
    cin >> hour;

    if (hour < 0 || hour > 23) {
        cout << "Invalid hour. Enter a value between 0 and 23.\n";
        return false;
    }

    cout << "Enter " << label << " minutes (0-59): ";
    cin >> minute;

    if (minute < 0 || minute > 59) {
        cout << "Invalid minutes. Enter a value between 0 and 59.\n";
        return false;
    }

    time = hour * 60 + minute;

    return true;
}

string formatTime(int time) {
    time = (time % 1440 + 1440) % 1440;

    int hour = time / 60;
    int minute = time % 60;

    string h = (hour < 10 ? "0" : "") + to_string(hour);
    string m = (minute < 10 ? "0" : "") + to_string(minute);

    return h + ":" + m;
}

class FlightManagementSystem {
private:
    record* root = nullptr;

    Runway_management_system* runway = nullptr;

    void destroy(record* node) {
        if (node == nullptr)
            return;

        destroy(node->left);
        destroy(node->right);

        delete node;
    }

    void collectQueuedHelper(record* node, record* arr[], int& count, int maxCount) {
        if (node == nullptr)
            return;

        collectQueuedHelper(node->left, arr, count, maxCount);

        if (node->inQueue && count < maxCount) {
            arr[count++] = node;
        }

        collectQueuedHelper(node->right, arr, count, maxCount);
    }

public:
    int noflights = 0;

    void attach(Runway_management_system* r) {
        runway = r;
    }

    void notifyRunway(int id);       
    void removeFromRunway(int id);   

    void collectQueued(record* arr[], int& count, int maxCount) {
        collectQueuedHelper(root, arr, count, maxCount);
    }

    int calculateArrival(int departure, int duration) {
        return departure + duration;
    }

    bool insert(record* node) {
        if (root == nullptr) {
            root = node;
            noflights++;
            return true;
        }

        record* y = root;

        while (true) {
            if (node->flightID < y->flightID) {
                if (y->left == nullptr) {
                    y->left = node;
                    break;
                }

                y = y->left;
            }
            else if (node->flightID > y->flightID) {
                if (y->right == nullptr) {
                    y->right = node;
                    break;
                }

                y = y->right;
            }
            else {
                return false;
            }
        }
        noflights++;
        return true;
    }

    void printRecord(record* node) {
        cout << "\nFlight ID: " << node->flightID << endl;
        cout << "Flight Departure Time: "
            << formatTime(node->departure) << endl;
        cout << "Scheduled Arrival Time: "
            << formatTime(node->arrival) << endl;
        cout << "Estimated Arrival Time: "
            << formatTime(node->ETA) << endl;
        cout << "Flight Duration: " << node->duration << " minutes" << endl;
        cout << "Price: " << node->price << endl;
        cout << "Flight Source: " << node->source << endl;
        cout << "Flight Destination: " << node->destination << endl;
        cout << "Status: " << node->status << endl;
    }

    void inorder(record* node) {
        if (node == nullptr)
            return;

        inorder(node->left);
        printRecord(node);
        cout << endl;
        inorder(node->right);
    }

    record* findByID(int id) {
        record* y = root;

        while (y != nullptr && y->flightID != id) {
            if (id < y->flightID)
                y = y->left;
            else
                y = y->right;
        }

        return y;
    }

    void addflight() {
        record* temp = new record();

        cout << "Enter Flight ID: ";
        cin >> temp->flightID;

        if (findByID(temp->flightID) != nullptr) {
            cout << "ERROR: Flight ID already exists. Enter a unique Flight ID.\n";
            delete temp;
            return;
        }

        if (!inputTime("departure", temp->departure)) {
            delete temp;
            return;
        }

        cout << "Enter flight duration in minutes: ";
        cin >> temp->duration;

        if (temp->duration <= 0) {
            cout << "Duration must be positive.\n";
            delete temp;
            return;
        }

        cout << "Enter flight price: ";
        cin >> temp->price;

        if (temp->price < 0) {
            cout << "Price cannot be negative.\n";
            delete temp;
            return;
        }

        temp->arrival = calculateArrival(temp->departure, temp->duration);
        temp->ETA = temp->arrival;

        cin.ignore(10000, '\n');

        cout << "Enter source: ";
        getline(cin, temp->source);

        cout << "Enter destination: ";
        getline(cin, temp->destination);

        temp->status = "Scheduled";

        if (!insert(temp)) {
            cout << "Duplicate flight ID - not inserted.\n";
            delete temp;
            return;
        }

        cout << "Flight added successfully." << endl;
        saveToFile();
    }

    void updateStatus() {
        int id, delay, early;
        string update;

        if (noflights == 0) {
            cout << "No flights in the system." << endl;
            return;
        }

        cout << "Enter flight ID: ";
        cin >> id;

        record* temp = findByID(id);

        if (temp == nullptr) {
            cout << "Flight not found." << endl;
            return;
        }

        cout << "Current flight status: " << temp->status << endl;

        cout << "Enter updated status (Early/Scheduled/Delayed/Cancelled): ";
        getline(cin, update);

        if (equalsIgnoreCase(update, "cancelled")) {
            temp->status = "Cancelled";
            cout << "Flight status updated to Cancelled." << endl;

            notifyRunway(id);  
        }
        else if (equalsIgnoreCase(update, "delayed")) {
            cout << "Enter minutes by which flight is delayed (0-99): ";
            cin >> delay;

            if (delay <= 0 || delay > 99) {
                cout << "Delay must be between 1 and 99 minutes." << endl;
                return;
            }

            temp->ETA =
                calculateArrival(temp->arrival, delay);

            temp->status = "Delayed";
            temp->delayedminutes = delay;  

            cout << "Flight status updated successfully." << endl;

            cout << "Scheduled Arrival Time: "
                << formatTime(temp->arrival) << endl;

            cout << "New Estimated Arrival Time: "
                << formatTime(temp->ETA) << endl;

            notifyRunway(id);   
        }
        else if (equalsIgnoreCase(update, "scheduled")) {
            temp->status = "Scheduled";
            temp->ETA = temp->arrival;
            temp->delayedminutes = 0;   // CHANGED: no delay any more

            cout << "Flight status updated to Scheduled." << endl;

            cout << "Estimated Arrival Time: "
                << formatTime(temp->ETA) << endl;

            notifyRunway(id);   // CHANGED: priority drops back to the scheduled band
        }
        else if (equalsIgnoreCase(update, "early")) {
            cout << "Enter minutes by which flight is early (0-99): ";
            cin >> early;

            if (early <= 0 || early > 99) {
                cout << "Early must be between 1 and 99 minutes." << endl;
                return;
            }

            temp->ETA =
                calculateArrival(temp->arrival, -early);

            temp->status = "Early";
            temp->delayedminutes = 0;   // CHANGED: early flights carry no delay

            cout << "Flight status updated successfully." << endl;

            cout << "Scheduled Arrival Time: "
                << formatTime(temp->arrival) << endl;

            cout << "New Estimated Arrival Time: "
                << formatTime(temp->ETA) << endl;

            notifyRunway(id);   // CHANGED: update heap as well
        }
        else {
            cout << "Invalid status. Please enter Scheduled, Delayed, Early or Cancelled." << endl;
        }
    }

    void flightserved(int id) {
        record* temp = findByID(id);
        if (temp == nullptr) {
            cout << "Flight not found." << endl;
            return;
        }
        temp->status = "Served";
        temp->inQueue = false;      
        temp->delayedminutes = 0;   
        cout << "Flight marked as served." << endl;
    }

    void search(int key) {
        record* y = findByID(key);

        if (y == nullptr) {
            cout << "Flight not in system" << endl;
            return;
        }

        printRecord(y);
    }

    void deleteflight(int key) {
        record* y = root;
        record* parent = nullptr;

        while (y != nullptr && y->flightID != key) {
            parent = y;

            if (key < y->flightID)
                y = y->left;
            else
                y = y->right;
        }

        if (y == nullptr) {
            cout << "Flight not found" << endl;
            return;
        }

        removeFromRunway(key);   

        if (y->left != nullptr && y->right != nullptr) {

            record* succParent = y;
            record* succ = y->right;

            while (succ->left != nullptr) {
                succParent = succ;
                succ = succ->left;
            }

            y->flightID = succ->flightID;
            y->departure = succ->departure;
            y->arrival = succ->arrival;
            y->ETA = succ->ETA;
            y->duration = succ->duration;
            y->price = succ->price;
            y->source = succ->source;
            y->destination = succ->destination;
            y->status = succ->status;
            y->delayedminutes = succ->delayedminutes;  
            y->inQueue = succ->inQueue;                 

            parent = succParent;
            y = succ;
        }

        record* child = (y->left != nullptr) ? y->left : y->right;

        if (parent == nullptr)
            root = child;
        else if (parent->left == y)
            parent->left = child;
        else
            parent->right = child;

        delete y;
        noflights--;

        cout << "Flight deleted." << endl;
    }

    void displayall() {
        if (root == nullptr) {
            cout << "No flights in the system." << endl;
            return;
        }

        inorder(root);
    }

    void saveToFile() {
        ofstream out(file);

        if (!out) {
            cout << "Could not open " << file << " for writing." << endl;
            return;
        }

        if (root == nullptr) {
            cout << "No flights to save." << endl;
            return;
        }

        save(root, out);

        out.close();

        cout << "Saved " << noflights << " flight(s) to "
            << file << endl;
    }

    void save(record* node, ofstream& out) {
        if (node == nullptr)
            return;

        save(node->left, out);

        out << node->flightID << '|'
            << node->departure << '|'
            << node->arrival << '|'
            << node->ETA << '|'
            << node->duration << '|'
            << node->price << '|'
            << node->source << '|'
            << node->destination << '|'
            << node->status << '|'
            << node->delayedminutes << '|'      
            << (node->inQueue ? 1 : 0) << '\n'; 

        save(node->right, out);
    }

    void loadFromFile() {
        ifstream in(file);

        if (!in) {
            cout << "Could not open " << file << " for reading." << endl;
            return;
        }

        destroy(root);
        root = nullptr;
        noflights = 0;

        string line;

        while (getline(in, line)) {
            if (line.empty())
                continue;

            stringstream ss(line);
            string field;

            record* r = new record();

            getline(ss, field, '|');
            r->flightID = stoi(field);

            getline(ss, field, '|');
            r->departure = stoi(field);

            getline(ss, field, '|');
            r->arrival = stoi(field);

            getline(ss, field, '|');
            r->ETA = stoi(field);

            getline(ss, field, '|');
            r->duration = stoi(field);

            getline(ss, field, '|');
            r->price = stoi(field);

            getline(ss, r->source, '|');
            getline(ss, r->destination, '|');
            getline(ss, r->status, '|');  

            if (getline(ss, field, '|') && !field.empty())
                r->delayedminutes = stoi(field);
            if (getline(ss, field, '|') && !field.empty())
                r->inQueue = (field == "1");

            if (!insert(r))
                delete r;
        }

        cout << "Loaded " << noflights
            << " flight(s) from " << file << "." << endl;
    }

    void roundTripSearch() {
        if (root == nullptr) {
            cout << "No flights in system.\n";
            return;
        }

        cin.ignore(10000, '\n');

        string src, dst;

        cout << "Enter origin city: ";
        getline(cin, src);

        cout << "Enter destination city: ";
        getline(cin, dst);

        if (equalsIgnoreCase(src, dst)) {
            cout << "Origin and destination must be different.\n";
            return;
        }

        record* outbound = new record[noflights];
        int outCount = 0;

        record* returning = new record[noflights];
        int retCount = 0;

        collectByRoute(root, src, dst, outbound, outCount);
        collectByRoute(root, dst, src, returning, retCount);

        if (outCount == 0) {
            cout << "No outbound flights from " << src << " to " << dst << endl;
        }
        else {
            cout << " \nOUTBOUND: " << src << " -> " << dst << endl;

            for (int i = 0; i < outCount; ++i)
                printCompact(&outbound[i]);
        }

        if (retCount == 0) {
            cout << "No return flights from " << dst << " to " << src << endl;
        }
        else {
            cout << "\nRETURN: " << dst << " -> " << src << endl;

            for (int i = 0; i < retCount; ++i)
                printCompact(&returning[i]);
        }

        delete[] outbound;
        delete[] returning;
    }

    void collectByRoute(record* node, const string& src,
        const string& dst, record* arr, int& count) {

        if (node == nullptr)
            return;

        collectByRoute(node->left, src, dst, arr, count);

        if (equalsIgnoreCase(node->source, src) &&
            equalsIgnoreCase(node->destination, dst) &&
            !equalsIgnoreCase(node->status, "Cancelled")) {

            arr[count] = *node;
            arr[count].left = nullptr;
            arr[count].right = nullptr;
            count++;
        }

        collectByRoute(node->right, src, dst, arr, count);
    }

    void printCompact(record* node) {
        cout << " \n [ID " << node->flightID << "]\n"
            << node->source << " -> " << node->destination
            << "| Dep: " << formatTime(node->departure)
            << " Arr: " << formatTime(node->arrival)
            << " \nETA: " << formatTime(node->ETA)
            << "| " << node->duration << " min"
            << " (" << node->status << ")" << endl;
    }

    ~FlightManagementSystem() {
        destroy(root);
    }
};

class Runway_management_system {

    FlightManagementSystem& fms;
    record* flights[101];
    int total = 0;

public:
    Runway_management_system(FlightManagementSystem& f) : fms(f) {
        fms.attach(this); 
    }

    ~Runway_management_system() {

        for (int i = 1; i <= total; i++) {
            delete flights[i];
        }
    }

    bool prioritycmp(record* a, record* b) {

        if (a->priorityscore != b->priorityscore) {
            return a->priorityscore > b->priorityscore;
        }

        if (a->departure != b->departure) {
            return a->departure < b->departure;
        }

        return a->flightID < b->flightID;
    }

    void heapify(record* A[], int i, int heapsize) {

        int L = i * 2;
        int R = i * 2 + 1;

        int highest = i;

        if (L <= heapsize && prioritycmp(A[L], A[highest])) {
            highest = L;
        }

        if (R <= heapsize && prioritycmp(A[R], A[highest])) {
            highest = R;
        }

        if (highest != i) {

            record* temp = A[i];
            A[i] = A[highest];
            A[highest] = temp;

            heapify(A, highest, heapsize);
        }
    }

    void heapifyUp(int i) {

        while (i > 1 && prioritycmp(flights[i], flights[i / 2])) {

            record* temp = flights[i];

            flights[i] = flights[i / 2];
            flights[i / 2] = temp;

            i = i / 2;
        }
    }

    void buildheap(record* A[], int n, int& heapsize) {

        heapsize = n;

        for (int i = n / 2; i >= 1; i--) {
            heapify(A, i, heapsize);
        }
    }

    void heapsort(record* A[], int n) {

        int heapsize;

        buildheap(A, n, heapsize);

        for (int i = n; i >= 2; i--) {

            record* temp = A[i];
            A[i] = A[1];
            A[1] = temp;

            heapsize--;

            heapify(A, 1, heapsize);
        }
    }

    void insert(record* r) {

        if (total >= 100) {

            cout << "Maximum Flight Capacity Reached!" << endl;

            delete r;
            return;
        }

        total++;

        flights[total] = r;

        heapifyUp(total);
    }

    int flightpriority(string stat, int delay) {

        if (equalsIgnoreCase(stat, "scheduled") || equalsIgnoreCase(stat, "early")) {
            return 100 + delay;
        }

        else if (equalsIgnoreCase(stat, "delayed")) {
            return 200 + delay;
        }

        else if (equalsIgnoreCase(stat, "emergency")) {
            return 300 + delay;
        }
        else {
            cout << "Invalid Status Entered" << endl;
            return 0;
        }
    }

    void removeFromQueue(int id) {

        int i = 1;

        while (i <= total && flights[i]->flightID != id) {
            i++;
        }

        if (i > total) {
            return;
        }

        record* gone = flights[i];

        flights[i] = flights[total];
        total--;

        if (i <= total) {
            heapifyUp(i);
            heapify(flights, i, total);
        }

        delete gone;
    }

    void sync(int id) {

        record* master = fms.findByID(id);
        record* q = searchflight(id);

        if (master == nullptr || q == nullptr) {
            return;
        }

        if (equalsIgnoreCase(master->status, "cancelled")) {

            master->inQueue = false;
            removeFromQueue(id);

            cout << "Cancelled flight removed from the runway queue." << endl;

            return;
        }

        q->status = master->status;
        q->delayedminutes = master->delayedminutes;
        q->ETA = master->ETA;

        q->priorityscore = flightpriority(q->status, q->delayedminutes);

        int i = 1;

        while (i <= total && flights[i] != q) {
            i++;
        }
        heapifyUp(i);
        heapify(flights, i, total);

        cout << "Runway queue priority score updated to "
            << q->priorityscore << "." << endl;
    }

    void Register() {

        if (total >= 100) {

            cout << "Maximum Flight Capacity Reached!" << endl;

            return;
        }

        int id, durat;

        cout << "Enter Flight ID: ";
        cin >> id;

        if (id <= 0) {

            cout << "Invalid Flight ID! It must be a positive number" << endl;

            return;
        }

        if (searchflight(id) != nullptr) {

            cout << "Flight ID Already Exists in the Departure Queue!" << endl;

            return;
        }

        record* temp = new record();

        temp->flightID = id;

        record* master = fms.findByID(id);

        if (master != nullptr) {

            cout << "Flight found in file, added through flight management class" << endl;

            temp->departure = master->departure;
            temp->duration = master->duration;
            temp->price = master->price;
            temp->source = master->source;
            temp->destination = master->destination;
            temp->arrival = master->arrival;
            temp->status = master->status;
            temp->delayedminutes = master->delayedminutes;
            temp->ETA = master->ETA;
            temp->priorityscore = flightpriority(temp->status, temp->delayedminutes);
        }
        else {

            if (!inputTime("Departure", temp->departure)) {

				cout << "Invalid Departure Time!" << endl;
                delete temp;
                return;
            }

            cout << "Enter Duration (minutes): ";
            cin >> durat;

            if (durat <= 0) {

                cout << "Invalid Duration!" << endl;

                delete temp;

                return;
            }

            temp->duration = durat;

            cout << "Enter flight price: ";
            cin >> temp->price;

            if (temp->price < 0) {

                cout << "Price cannot be negative." << endl;

                delete temp;

                return;
            }

            cout << "Enter source: ";
            cin.ignore();
            getline(cin, temp->source);

            cout << "Enter destination: ";
            getline(cin, temp->destination);

            temp->arrival = fms.calculateArrival(temp->departure, temp->duration);
            temp->ETA = temp->arrival;
            temp->delayedminutes = 0;
            temp->status = "scheduled";
            temp->priorityscore = flightpriority(temp->status, temp->delayedminutes);
        }


        if (master == nullptr) {

            record* bstcopy = new record(*temp);
            bstcopy->left = bstcopy->right = nullptr;
            bstcopy->status = "Scheduled";

            fms.insert(bstcopy);
        }

        insert(temp);

        saveToFile();

        cout << "Flight Successfully Registered!" << endl;
    }

    void viewnextflight() {

        if (total == 0) {

            cout << "No Flights Registered!!" << endl;

            return;
        }

        record* temp = flights[1];

        cout << "===== NEXT FLIGHT =====" << endl;

        cout << "Flight ID: " << temp->flightID << endl;

        cout << "Departure Time: "
            << formatTime(temp->departure) << endl;

        cout << "Arrival Time: "
            << formatTime(temp->arrival) << endl;

        cout << "Duration: "
            << temp->duration << " minutes" << endl;

        cout << "Status: " << temp->status << endl;

        cout << "Delayed Minutes: "
            << temp->delayedminutes << endl;

        cout << "Priority Score: "
            << temp->priorityscore << endl;
    }

    void clearflight() {

        if (total == 0) {

            cout << "No Flights Registered!!" << endl;

            return;
        }

        record* temp = flights[1];

        cout << "===== FLIGHT CLEARED FOR TAKEOFF =====" << endl;

        cout << "Flight ID: " << temp->flightID << endl;

        cout << "Priority Score: "
            << temp->priorityscore << endl;

        flights[1] = flights[total];

        total--;

        if (total > 0) {

            heapify(flights, 1, total);
        }
        int served = temp->flightID;
        delete temp;

        fms.flightserved(served);
        saveToFile();

        cout << "Flight Successfully Cleared" << endl;
    }

    record* searchflight(int id) {

        for (int i = 1; i <= total; i++) {

            if (flights[i]->flightID == id) {

                return flights[i];
            }
        }

        return nullptr;
    }

    void declareEmergency(int key) {

        record* temp = searchflight(key);

        if (temp == nullptr) {

            cout << "Flight Not Found!" << endl;

            return;
        }

        if (equalsIgnoreCase(temp->status, "emergency")) {

            cout << "Flight has Already been Declared as Emergency"
                << endl;

            return;
        }

        temp->status = "emergency";

        temp->priorityscore =
            flightpriority(temp->status, temp->delayedminutes);

        int i = 1;

        while (i <= total && flights[i] != temp) {
            i++;
        }

        heapifyUp(i);

        saveToFile();

        cout << "Flight Successfully Declared as Emergency!" << endl;
    }

    void displaydepartureboard() {

        if (total == 0) {

            cout << "No Flights Registered!" << endl;

            return;
        }

        record* temp[101];

        for (int i = 1; i <= total; i++) {

            temp[i] = flights[i];
        }

        heapsort(temp, total);

        cout << "===== DEPARTURE BOARD =====" << endl;

        for (int i = total; i >= 1; i--) {

            cout << "Flight ID: "
                << temp[i]->flightID << endl;

            cout << "Departure: "
                << formatTime(temp[i]->departure) << endl;

            cout << "Arrival: "
                << formatTime(temp[i]->arrival) << endl;

            cout << "Duration: "
                << temp[i]->duration << " minutes" << endl;

            cout << "Status: "
                << temp[i]->status << endl;

            cout << "Delayed Minutes: "
                << temp[i]->delayedminutes << endl;

            cout << "Priority Score: "
                << temp[i]->priorityscore << "\n" << endl;
        }
    }

    void reportdelay(int id) {

        int min;

        if (total == 0) {

            cout << "No Flights Registered!!" << endl;

            return;
        }

        record* temp = searchflight(id);

        if (temp == nullptr) {

            cout << "Flight Not Found!" << endl;

            return;
        }

        cout << "Enter Minutes of Delay (0-99): ";
        cin >> min;

        if (min < 0 || min > 99) {

            cout << "Invalid minutes!!" << endl;

            return;
        }

        temp->delayedminutes = min;

        if (!equalsIgnoreCase(temp->status, "emergency")) {

            temp->status = (min == 0) ? "scheduled" : "delayed";
        }

        temp->priorityscore =
            flightpriority(temp->status, temp->delayedminutes);

        int i = 1;

        while (i <= total && flights[i] != temp) {
            i++;
        }

        heapifyUp(i);
        heapify(flights, i, total);

        saveToFile();

        cout << "Delay Successfully Uploaded!" << endl;
    }

    int getTotalFlights() {

        return total;
    }

    void saveToFile() {

        for (int i = 1; i <= total; i++) {

            record* master = fms.findByID(flights[i]->flightID);

            if (master == nullptr) {
                continue;
            }

            master->inQueue = true;
            master->delayedminutes = flights[i]->delayedminutes;

            if (!equalsIgnoreCase(master->status, flights[i]->status)) {
                master->status = flights[i]->status;
            }

            if (!equalsIgnoreCase(flights[i]->status, "early")) {
                master->ETA = master->arrival + flights[i]->delayedminutes;
            }
        }

        fms.saveToFile();
    }

    void loadFromFile() {

        for (int i = 1; i <= total; i++) {

            delete flights[i];
        }

        total = 0;

        record* queued[100];
        int count = 0;

        fms.collectQueued(queued, count, 100);

        for (int i = 0; i < count; i++) {

            record* temp = new record(*queued[i]);   
            temp->left = temp->right = nullptr;

            temp->priorityscore =
                flightpriority(temp->status, temp->delayedminutes);

            insert(temp);
        }

        cout << "Loaded " << total
            << " queued flight(s) from " << file << endl;
    }
};

void FlightManagementSystem::notifyRunway(int id) {
    if (runway != nullptr) {
        runway->sync(id);
    }
}

void FlightManagementSystem::removeFromRunway(int id) {
    if (runway != nullptr) {
        runway->removeFromQueue(id);
    }
}

int main() {
    FlightManagementSystem hi;
    Runway_management_system runway(hi);
    hi.loadFromFile();
    runway.loadFromFile();  

    int choice = 0, choice1 = 0, choice2 = 0, key = 0;

    cout << "1. FLIGHT MANAGEMNET SYSTEM\n"
         << "2. RUNWAY MANAGEMENT SYSTEM\n"
         << "3. EXIT\n"
         << "Enter your choice: " << endl;

    cin >> choice;

    do {

        switch (choice) {

        case 1:
            do {

                cout << "===== Flight Management System =====" << endl;
                cout << "1. Add a flight" << endl;
                cout << "2. Search for a flight" << endl;
                cout << "3. Update the status of flight" << endl;
                cout << "4. Delete a flight" << endl;
                cout << "5. Display all flights" << endl;
                cout << "6. Search round-trip flights" << endl;
                cout << "7. Save flights to file" << endl;
                cout << "8. Exit" << endl;
                cout << "Choice: ";

                cin >> choice1;

                switch (choice1) {
                case 1:
                    hi.addflight();
                    break;

                case 2:
                    if (hi.noflights == 0)
                        cout << "There are no flights." << endl;
                    else {
                        cout << "Enter the flight ID that needs to be searched: ";
                        cin >> key;
                        hi.search(key);
                    }
                    break;

                case 3:
                    hi.updateStatus();
                    break;

                case 4:
                    if (hi.noflights == 0)
                        cout << "There are no flights." << endl;
                    else {
                        cout << "Enter the flight ID that needs to be deleted: ";
                        cin >> key;
                        hi.deleteflight(key);
                    }
                    break;

                case 5:
                    hi.displayall();
                    break;

                case 6:
                    hi.roundTripSearch();
                    break;

                case 7:
                    hi.saveToFile();
                    break;

                case 8:
                    cout << "Goodbye!" << endl;
                    return 0;

                default:
                    cout << "Invalid choice!!!" << endl;
                }

            } while (choice1 != 8);

            break;

        case 2:
            do {
                cout << "===== AIRPORT RUNWAY MANAGEMENT =====" << endl;
                cout << "1. Register Flight" << endl;
                cout << "2. View Next Flight" << endl;
                cout << "3. Clear Flight for Takeoff" << endl;
                cout << "4. Declare Emergency" << endl;
                cout << "5. Report Flight Delay" << endl;
                cout << "6. Display Departure Board" << endl;
                cout << "7. EXIT" << endl;
                cout << "Enter Your Choice: ";
                cin >> choice2;

                switch (choice2) {

                case 1:

                    runway.Register();
                    break;

                case 2:

                    runway.viewnextflight();
                    break;

                case 3:

                    runway.clearflight();
                    break;

                case 4:

                    if (runway.getTotalFlights() == 0) {

                        cout << "No Flights Registered!!" << endl;
                        break;
                    }

                    cout << "Enter the Flight ID: ";
                    cin >> key;

                    runway.declareEmergency(key);
                    break;

                case 5:

                    if (runway.getTotalFlights() == 0) {

                        cout << "No Flights Registered!!" << endl;
                        break;
                    }

                    cout << "Enter the Flight ID: ";
                    cin >> key;

                    runway.reportdelay(key);
                    break;

                case 6:

                    runway.displaydepartureboard();
                    break;

                case 7:

                    cout << "Exiting" << endl;
                    return 0;

                default:

                    cout << "Invalid Choice!!" << endl;
                }

            } while (choice2 != 7);

            break;

        case 3:
            cout << "Exiting" << endl;
            return 0;

        default:
            cout << "Invalid choice!!!" << endl;
        }

    } while (choice > 0 && choice < 4);


    return 0;
}