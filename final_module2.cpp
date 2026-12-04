#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
using namespace std;

const int MAX = 100;

struct Flight
{
    int flightID;
    string source;
    string destination;
    string airline;
    string departureTime;
    double duration;
    double ticketPrice;
    string status;              
    int adjustmentMinutes;
    string cabinClass;
    string meal;
};

struct Node
{
    Flight flight;
    Node* left;
    Node* right;
};
struct HeapItem
{
    int flightID;
    int departureMinutes;
    int priorityScore;
};

Node* root = NULL;

HeapItem heap[MAX + 1];
int heapSize = 0;

void SaveToFile();
void RemoveFromQueue(int id);
// INSERT FLIGHT
Node* Insert(Node* current, Flight f)
{
    if (current == NULL)
    {
        Node* temp = new Node;

        temp->flight = f;
        temp->left = NULL;
        temp->right = NULL;

        return temp;
    }

    if (f.flightID < current->flight.flightID)
        current->left = Insert(current->left, f);

    else if (f.flightID > current->flight.flightID)
        current->right = Insert(current->right, f);

    else
        cout << "Duplicate Flight ID!" << endl;

    return current;
}

// SEARCH FLIGHT

Node* Search(Node* current, int id)
{
    if (current == NULL)
        return NULL;

    if (current->flight.flightID == id)
        return current;

    if (id < current->flight.flightID)
        return Search(current->left, id);

    return Search(current->right, id);
}

// FIND MINIMUM

Node* FindMinimum(Node* current)
{
    if (current == NULL)
        return NULL;

    if (current->left == NULL)
        return current;

    return FindMinimum(current->left);
}

// DELETE FLIGHT

Node* Delete(Node* current, int id)
{
    if (current == NULL)
        return NULL;

    if (id < current->flight.flightID)
        current->left = Delete(current->left, id);

    else if (id > current->flight.flightID)
        current->right = Delete(current->right, id);

    else
    {
        if (current->left == NULL)
        {
            Node* temp = current->right;
            delete current;
            return temp;
        }

        if (current->right == NULL)
        {
            Node* temp = current->left;
            delete current;
            return temp;
        }

        Node* temp = FindMinimum(current->right);

        current->flight = temp->flight;

        current->right = Delete(current->right, temp->flight.flightID);
    }

    return current;
}

void DeleteFlight(int id)
{
    if (Search(root, id) == NULL)
    {
        cout << "Flight not found!" << endl;
        return;
    }

    RemoveFromQueue(id);        

    root = Delete(root, id);

    cout << "Flight deleted successfully!" << endl;

    SaveToFile();
}
int TimeToMinutes(string t)
{
    int hours, minutes;
    char colon;

    stringstream input(t);

    if (!(input >> hours >> colon >> minutes))
        return 0;

    if (colon != ':' || hours < 0 || hours > 23 ||
        minutes < 0 || minutes > 59)
        return 0;

    return (hours * 60) + minutes;
}


int DurationToMinutes(double d)
{
    double m = d * 60;

    if (m >= 0)
        return (int)(m + 0.5);

    return (int)(m - 0.5);
}


string MinutesToTime(int total)
{
    total = total % 1440;

    if (total < 0)
        total += 1440;

    int hours = total / 60;
    int minutes = total % 60;

    stringstream output;

    if (hours < 10)
        output << "0";
    output << hours;

    output << ":";

    if (minutes < 10)
        output << "0";
    output << minutes;

    return output.str();
}


int CalculatePriority(Flight f)
{
    int d = f.adjustmentMinutes;

    if (d < 0)
        d = 0;
    if (d > 99)
        d = 99;

    if (f.status == "Emergency")
        return 300 + d;

    if (f.status == "Delayed")
        return 200 + d;

    return 100;     
}

bool Higher(HeapItem a, HeapItem b)
{
    if (a.priorityScore != b.priorityScore)
        return a.priorityScore > b.priorityScore;

    if (a.departureMinutes != b.departureMinutes)
        return a.departureMinutes < b.departureMinutes;

    return a.flightID < b.flightID;
}

int Parent(int i) {
    return i / 2;
}
int Left(int i) {
    return 2 * i;
}
int Right(int i) {
    return 2 * i + 1;
}

void Swap(HeapItem A[], int i, int j)
{
    HeapItem temp = A[i];
    A[i] = A[j];
    A[j] = temp;
}

void MaxHeapify(HeapItem A[], int size, int i)
{
    int l = Left(i);
    int r = Right(i);
    int largest = i;

    if (l <= size && Higher(A[l], A[largest]))
        largest = l;

    if (r <= size && Higher(A[r], A[largest]))
        largest = r;

    if (largest != i)
    {
        Swap(A, i, largest);
        MaxHeapify(A, size, largest);
    }
}

// BUILD-MAX-HEAP(A)
void BuildMaxHeap(HeapItem A[], int size)
{
    for (int i = size / 2; i >= 1; i--)
        MaxHeapify(A, size, i);
}

// HEAP-EXTRACT-MAX(A)
HeapItem HeapExtractMax(HeapItem A[], int &size)
{
    HeapItem max = A[1];
    A[1] = A[size];
    size--;
    MaxHeapify(A, size, 1);
    return max;
}


void HeapIncreaseKey(HeapItem A[], int i)
{
    while (i > 1 && Higher(A[i], A[Parent(i)]))
    {
        Swap(A, i, Parent(i));
        i = Parent(i);
    }
}

// MAX-HEAP-INSERT(A, key)
void MaxHeapInsert(HeapItem A[], int &size, HeapItem item)
{
    size++;
    A[size] = item;
    HeapIncreaseKey(A, size);
}


void FixPosition(int i)
{
    HeapIncreaseKey(heap, i);
    MaxHeapify(heap, heapSize, i);
}

// position of a flight in the heap 
int Find(int id)
{
    for (int i = 1; i <= heapSize; i++)
    {
        if (heap[i].flightID == id)
            return i;
    }
    return 0;
}

HeapItem MakeItem(Flight f)
{
    HeapItem item;
    item.flightID = f.flightID;
    item.departureMinutes = TimeToMinutes(f.departureTime);
    item.priorityScore = CalculatePriority(f);
    return item;
}


void SaveQueue()
{
    ofstream out("priority_flights.txt");

    for (int i = 1; i <= heapSize; i++)
    {
        Node* n = Search(root, heap[i].flightID);

        if (n == NULL)
            continue;

        Flight f = n->flight;

        out << f.flightID << " " << f.source << " " << f.destination << " "
            << f.airline << " " << f.departureTime << " " << f.status << " "
            << f.adjustmentMinutes << " " << heap[i].priorityScore << endl;
    }

    out.close();
}


void LoadQueue()
{
    ifstream in("priority_flights.txt");

    if (!in)
    {
        cout << "File priority_flights.txt not found." << endl;
        return;
    }

    heapSize = 0;

    int id, delay, oldPriority;
    string src, dest, air, dep, stat;

    while (heapSize < MAX &&
           in >> id >> src >> dest >> air >> dep >> stat >> delay >> oldPriority)
    {
        Node* n = Search(root, id);

        if (n != NULL && Find(id) == 0)
        {
            heapSize++;
            heap[heapSize] = MakeItem(n->flight);
        }
    }

    in.close();

    BuildMaxHeap(heap, heapSize);
    cout << heapSize << " flights loaded in departure queue and heap rebuilt." << endl;
}

bool AddToQueue(int id)
{
    Node* n = Search(root, id);

    if (n == NULL)
    {
        cout << "Flight not found in the flight database!" << endl;
        return false;
    }

    if (n->flight.status != "Scheduled" && n->flight.status != "Delayed")
    {
        cout << "Only Scheduled or Delayed flights can be registered!" << endl;
        return false;
    }

    if (Find(id) != 0)
    {
        cout << "Flight already in departure queue!" << endl;
        return false;
    }

    if (heapSize == MAX)
    {
        cout << "Departure queue is full!" << endl;
        return false;
    }

    MaxHeapInsert(heap, heapSize, MakeItem(n->flight));
    SaveQueue();
    return true;
}

// remove a flight from the queue (does nothing if it is not there)
void RemoveFromQueue(int id)
{
    int i = Find(id);

    if (i == 0)
        return;

    heap[i] = heap[heapSize];
    heapSize--;

    if (i <= heapSize)
        FixPosition(i);

    SaveQueue();
}

void UpdateQueuePriority(int id)
{
    int i = Find(id);

    if (i == 0)
        return;

    Node* n = Search(root, id);

    if (n == NULL)
        return;

    heap[i].priorityScore = CalculatePriority(n->flight);
    FixPosition(i);
    SaveQueue();
}


void Display(Node* current)
{
    if (current == NULL)
        return;

    Flight f = current->flight;

    int departure = TimeToMinutes(f.departureTime);
    int travel = DurationToMinutes(f.duration);

    int arrival = departure + travel;

    if (f.status == "Delayed" || f.status == "Emergency")
        arrival = arrival + f.adjustmentMinutes;

    else if (f.status == "Early")
        arrival = arrival - f.adjustmentMinutes;

    cout << endl;
    cout << "Flight ID: " << f.flightID << endl;
    cout << "Source: " << f.source << endl;
    cout << "Destination: " << f.destination << endl;
    cout << "Airline: " << f.airline << endl;
    cout << "Departure: " << f.departureTime << endl;
    cout << "Duration: " << f.duration << " hours" << endl;
    cout << "Ticket Price: " << f.ticketPrice << endl;
    cout << "Status: " << f.status << endl;

    if (f.status == "Delayed" , f.status == "Emergency")
        cout << "Delay: " << f.adjustmentMinutes << " minutes" << endl;

    else if (f.status == "Early")
        cout << "Early By: " << f.adjustmentMinutes << " minutes" << endl;

    cout << "Expected Arrival: " << MinutesToTime(arrival) << endl;
    cout << "Cabin Class: " << f.cabinClass << endl;
    cout << "Meal: " << f.meal << endl;

    int pos = Find(f.flightID);

    if (pos != 0)
        cout << "In Departure Queue: Yes (Priority " << heap[pos].priorityScore << ")" << endl;
    else
        cout << "In Departure Queue: No" << endl;
}

// DISPLAY ALL FLIGHTS 

void DisplayAll(Node* current)
{
    if (current == NULL)
        return;

    DisplayAll(current->left);

    Display(current);

    DisplayAll(current->right);
}


void DisplayQueueLine(HeapItem item)
{
    Node* n = Search(root, item.flightID);

    if (n == NULL)
        return;

    Flight f = n->flight;

    cout << "Flight " << f.flightID
         << " , " << f.source << " -> " << f.destination
         << " , " << f.airline
         << " , Dep: " << f.departureTime
         << " , " << f.status
         << " , Delay: " << f.adjustmentMinutes << " min"
         << " , Priority: " << item.priorityScore << endl;
}



void SelectBusinessMeal(Flight& f)
{
    int choice;

    cout << endl << "Business Class Food Menu" << endl;
    cout << "1. Grilled Chicken with Rice" << endl;
    cout << "2. Beef Steak Meal" << endl;
    cout << "3. Premium Vegetarian Meal" << endl;

    cout << "Select Meal: ";
    cin >> choice;

    while (choice < 1 || choice > 3)
    {
        cout << "Choose 1, 2 or 3: ";
        cin >> choice;
    }

    if (choice == 1)
        f.meal = "Grilled Chicken with Rice";
    else if (choice == 2)
        f.meal = "Beef Steak Meal";
    else
        f.meal = "Premium Vegetarian Meal";
}

void SelectMeal(Flight& f)
{
    int choice;

    cout << endl << "Select Cabin Class:" << endl;
    cout << "1. Business Class" << endl;
    cout << "2. Economy Class" << endl;

    cout << "Enter Choice: ";
    cin >> choice;

    while (choice != 1 && choice != 2)
    {
        cout << "Choose 1 or 2: ";
        cin >> choice;
    }

    if (choice == 1)
    {
        f.cabinClass = "Business Class";
        SelectBusinessMeal(f);
    }
    else
    {
        f.cabinClass = "Economy Class";
        f.meal = "Standard Economy Meal";
        cout << "Standard Economy Meal assigned." << endl;
    }
}


// ADD FLIGHT

void AddFlight()
{
    Flight f;

    cout << endl << "Enter Flight ID: ";
    cin >> f.flightID;

    if (Search(root, f.flightID) != NULL)
    {
        cout << "Duplicate Flight ID!" << endl;
        return;
    }

    cout << "Enter Source: ";
    cin >> f.source;

    cout << "Enter Destination: ";
    cin >> f.destination;

    cout << "Enter Airline: ";
    cin >> f.airline;

    cout << "Enter Departure Time (HH:MM): ";
    cin >> f.departureTime;
    while (TimeToMinutes(f.departureTime) == 0 && f.departureTime != "00:00")
    {
        cout << "Invalid time! Enter again (HH:MM): ";
        cin >> f.departureTime;
    }

    cout << "Enter Duration in Hours: ";
    cin >> f.duration;

    cout << "Enter Ticket Price: ";
    cin >> f.ticketPrice;

    f.status = "Scheduled";
    f.adjustmentMinutes = 0;

    f.cabinClass = "Economy Class";
    f.meal = "Standard Economy Meal";

    root = Insert(root, f);

    cout << "Flight added successfully!" << endl;

    SaveToFile();
}

// SEARCH FLIGHT BY ID

void FindFlight()
{
    int id;

    cout << endl << "Enter Flight ID: ";
    cin >> id;

    Node* result = Search(root, id);

    if (result == NULL)
        cout << "Flight not found!" << endl;
    else
        Display(result);
}

// MODIFY FLIGHT STATUS 

void ModifyStatus()
{
    int id;
    int choice;
    int minutes;

    cout << endl << "Enter Flight ID: ";
    cin >> id;

    Node* current = Search(root, id);

    if (current == NULL)
    {
        cout << "Flight not found!" << endl;
        return;
    }

    cout << endl;
    cout << "1. Delayed (report / update delay)" << endl;
    cout << "2. Early" << endl;
    cout << "3. Scheduled" << endl;
    cout << "4. Cancelled" << endl;

    cout << "Enter new status: ";
    cin >> choice;


    if (current->flight.status == "Emergency" && (choice == 2 || choice == 3))
    {
        cout << "An Emergency flight cannot be changed back." << endl;
        return;
    }

    if (choice == 1)
    {
        cout << "Enter delay in minutes (0-99): ";
        cin >> minutes;

        if (minutes < 0 || minutes > 99)
        {
            cout << "Invalid time!" << endl;
            return;
        }

        if (minutes == 0 && current->flight.status != "Emergency")
        {
            cout << "Delay must be 1-99. Use Scheduled for no delay." << endl;
            return;
        }

        
        if (current->flight.status != "Emergency")
            current->flight.status = "Delayed";

        current->flight.adjustmentMinutes = minutes;
    }

    else if (choice == 2)
    {
        cout << "Enter minutes early: ";
        cin >> minutes;

        if (minutes <= 0)
        {
            cout << "Invalid time!" << endl;
            return;
        }

        current->flight.status = "Early";
        current->flight.adjustmentMinutes = minutes;
    }

    else if (choice == 3)
    {
        current->flight.status = "Scheduled";
        current->flight.adjustmentMinutes = 0;
    }

    else if (choice == 4)
    {
        DeleteFlight(id);       
        return;
    }

    else
    {
        cout << "Invalid choice!" << endl;
        return;
    }

    cout << "Flight status updated successfully!" << endl;

    UpdateQueuePriority(id);   

    SaveToFile();

    Display(current);
}

// SAVE FLIGHTS 

void WriteData(Node* current, ofstream& file)
{
    if (current == NULL)
        return;

    Flight f = current->flight;

    file << f.flightID << ","
         << f.source << ","
         << f.destination << ","
         << f.airline << ","
         << f.departureTime << ","
         << f.duration << ","
         << f.ticketPrice << ","
         << f.status << ","
         << f.adjustmentMinutes << ","
         << f.cabinClass << ","
         << f.meal << endl;

    WriteData(current->left, file);

    WriteData(current->right, file);
}

void SaveToFile()
{
    ofstream file("flights.txt");

    if (!file)
    {
        cout << "File cannot be opened!" << endl;
        return;
    }

    WriteData(root, file);

    file.close();

    cout << "Records saved successfully!" << endl;
}

// SURPRISE FEATURE 

void SurpriseFeature()
{
    int id;

    cout << endl << "Enter Flight ID for Cabin Class and Meal Service: ";
    cin >> id;

    Node* result = Search(root, id);

    if (result == NULL)
    {
        cout << "Flight not found!" << endl;
        return;
    }

    cout << endl << "Flight ID: " << id << endl;
    cout << "Current Cabin Class: " << result->flight.cabinClass << endl;
    cout << "Current Meal: " << result->flight.meal << endl;

    SelectMeal(result->flight);

    cout << endl << "Cabin Class and Meal updated successfully!" << endl;

    Display(result);

    SaveToFile();
}

// LOAD FLIGHTS

void LoadFromFile()
{
    ifstream file("flights.txt");

    if (!file)
    {
        cout << "No saved file found!" << endl;
        return;
    }

    root = NULL;
    Flight f;
    char comma;

    while (file >> f.flightID >> comma)
    {
        getline(file, f.source, ',');
        getline(file, f.destination, ',');
        getline(file, f.airline, ',');
        getline(file, f.departureTime, ',');
        file >> f.duration >> comma;
        file >> f.ticketPrice >> comma;
        getline(file, f.status, ',');
        file >> f.adjustmentMinutes >> comma;
        getline(file, f.cabinClass, ',');
        getline(file, f.meal);

        root = Insert(root, f);
    }

    file.close();
    cout << "Flights loaded!" << endl;
}


void AddToDepartureQueue()
{
    int id;

    cout << endl << "Enter Flight ID to add to departure queue: ";
    cin >> id;

    if (AddToQueue(id))
    {
        Node* n = Search(root, id);
        cout << "Flight added to departure queue. Priority score = "
             << CalculatePriority(n->flight) << endl;
    }
}

void ViewNext()
{
    if (heapSize == 0)
    {
        cout << "Departure queue is empty." << endl;
        return;
    }

    cout << endl << "Next flight to depart:" << endl;
    DisplayQueueLine(heap[1]);
}


void ClearFlight()
{
    int id;

    cout << endl << "Enter Flight ID to clear: ";
    cin >> id;

    if (Find(id) == 0)
    {
        cout << "Flight not in departure queue." << endl;
        return;
    }

    RemoveFromQueue(id);
    cout << "Flight cleared from departure queue." << endl;
}

void DeclareEmergency()
{
    int id;

    cout << endl << "Enter Flight ID: ";
    cin >> id;

    if (Find(id) == 0)
    {
        cout << "Flight not in departure queue!" << endl;
        return;
    }

    Node* n = Search(root, id);

    if (n->flight.status == "Emergency")
    {
        cout << "Flight is already an Emergency." << endl;
        return;
    }

    if (n->flight.status == "Early")
        n->flight.adjustmentMinutes = 0;    

    n->flight.status = "Emergency";

    UpdateQueuePriority(id);
    SaveToFile();

    cout << "Emergency declared." << endl;
}

void DisplayBoard()
{
    if (heapSize == 0)
    {
        cout << "Departure queue is empty." << endl;
        return;
    }

    
    HeapItem temp[MAX + 1];
    int tempSize = heapSize;
    for (int i = 1; i <= heapSize; i++)
        temp[i] = heap[i];

    cout << endl << " Departure Board " << endl;
    int rank = 1;
    while (tempSize > 0)
    {
        HeapItem item = HeapExtractMax(temp, tempSize);
        cout << rank << ". ";
        DisplayQueueLine(item);
        rank++;
    }
}

void DisplayHeapArray()
{
    cout << endl << "Heap array: ";
    for (int i = 1; i <= heapSize; i++)
        cout << heap[i].flightID << "(" << heap[i].priorityScore << ") ";
    cout << endl;
}



void AddTestFlight(int id, string src, string dest, string air, string dep,
                   double dur, double price, string stat, int delay)
{
    Flight f;
    f.flightID = id;
    f.source = src;
    f.destination = dest;
    f.airline = air;
    f.departureTime = dep;
    f.duration = dur;
    f.ticketPrice = price;
    f.status = stat;
    f.adjustmentMinutes = delay;
    f.cabinClass = "Economy Class";
    f.meal = "Standard Economy Meal";

    if (Search(root, id) == NULL)
        root = Insert(root, f);

    AddToQueue(id);
}

void LoadTestData()
{
    AddTestFlight(201, "Lahore", "Karachi", "PIA", "09:30", 1.75, 18000, "Scheduled", 0);
    AddTestFlight(202, "Karachi", "Islamabad", "Airblue", "08:00", 2.00, 22000, "Scheduled", 0);
    AddTestFlight(203, "Islamabad", "Lahore", "SereneAir", "10:15", 1.00, 12000, "Delayed", 20);
    AddTestFlight(204, "Lahore", "Skardu", "PIA", "11:00", 1.25, 24000, "Scheduled", 0);
    AddTestFlight(205, "Multan", "Karachi", "PIA", "07:45", 1.75, 16000, "Delayed", 35);
    AddTestFlight(206, "Karachi", "Lahore", "AirSial", "09:00", 1.75, 19000, "Delayed", 10);

    SaveToFile();
    cout << "Test data loaded." << endl;
}



int main()
{
    int choice;

    LoadFromFile();
    LoadQueue();

    do
    {
        cout << endl;
        cout << " FLIGHT MANAGEMENT SYSTEM " << endl;

        cout << " Flight Database (BST) " << endl;
        cout << "1. Add New Flight" << endl;
        cout << "2. Search Flight by ID" << endl;
        cout << "3. Delete Flight by ID" << endl;
        cout << "4. Display All Flights" << endl;
        cout << "5. Calculate Duration and ETA" << endl;
        cout << "6. Surprise Feature (Cabin Class and Meal Service)" << endl;
        cout << "9. Modify Flight Status (Delay / Early / Scheduled / Cancel)" << endl;
        cout<<endl;
        cout << "Runway Command (Max-Heap) " << endl;
        cout << "10. Add Flight to Departure Queue" << endl;
        cout << "11. View Next Flight to Depart" << endl;
        cout << "12. Clear Flight (Departed)" << endl;
        cout << "13. Declare Emergency" << endl;
        cout << "14. Display Departure Board" << endl;
        cout << "15. Show Heap Array" << endl;
        cout << "16. Load Test Data" << endl;
        cout << "17. Save Departure Queue" << endl;
        cout << "18. Reload Departure Queue from File" << endl;
        cout << "0. Exit" << endl;

        cout << "Enter your choice: ";
        cin >> choice;

        switch (choice)
        {
        case 1:
            AddFlight();
            break;

        case 2:
            FindFlight();
            break;

        case 3:
        {
            int id;

            cout << "Enter Flight ID: ";
            cin >> id;

            DeleteFlight(id);
            break;
        }

        case 4:
        case 5:
            if (root == NULL)
                cout << "No flights available!" << endl;
            else
                DisplayAll(root);

            break;

        case 6:
            SurpriseFeature();
            break;

        case 9:
            ModifyStatus();
            break;

        case 10:
            AddToDepartureQueue();
            break;

        case 11:
            ViewNext();
            break;

        case 12:
            ClearFlight();
            break;

        case 13:
            DeclareEmergency();
            break;

        case 14:
            DisplayBoard();
            break;

        case 15:
            DisplayHeapArray();
            break;

        case 16:
            LoadTestData();
            break;

        case 17:
            SaveQueue();
            cout << "Queue saved to priority_flights.txt" << endl;
            break;

        case 18:
            LoadQueue();
            break;

        case 0:
            SaveToFile();
            SaveQueue();
            cout << "Program ended." << endl;
            break;

        default:
            cout << "Invalid choice!" << endl;
        }

    } while (choice != 0);

    root = NULL;

    return 0;
}