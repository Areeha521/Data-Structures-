#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
using namespace std;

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

Node* root = NULL;

void SaveToFile();   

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

    root = Delete(root, id);

    cout << "Flight deleted successfully!" << endl;

    SaveToFile();   
}

// TIME CONVERSION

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

// DISPLAY FLIGHT

void Display(Node* current)
{
    if (current == NULL)
        return;

    Flight f = current->flight;

    int departure = TimeToMinutes(f.departureTime);
    int travel = DurationToMinutes(f.duration);

    int arrival = departure + travel;

    if (f.status == "Delayed")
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

    if (f.status == "Delayed")
        cout << "Delayed By: " << f.adjustmentMinutes << " minutes" << endl;

    else if (f.status == "Early")
        cout << "Early By: " << f.adjustmentMinutes << " minutes" << endl;

    cout << "Expected Arrival: " << MinutesToTime(arrival) << endl;
    cout << "Cabin Class: " << f.cabinClass << endl;
    cout << "Meal: " << f.meal << endl;
}

// DISPLAY ALL FLIGHTS (INORDER - sorted by Flight ID)

void DisplayAll(Node* current)
{
    if (current == NULL)
        return;

    DisplayAll(current->left);

    Display(current);

    DisplayAll(current->right);
}

// MEAL SELECTION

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
    cout << "1. Delayed" << endl;
    cout << "2. Early" << endl;
    cout << "3. Scheduled" << endl;
    cout << "4. Cancelled" << endl;

    cout << "Enter new status: ";
    cin >> choice;

    if (choice == 1)
    {
        cout << "Enter delay in minutes: ";
        cin >> minutes;

        if (minutes <= 0)
        {
            cout << "Invalid time!" << endl;
            return;
        }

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

    SaveToFile();   

    Display(current);
}

// SAVE FLIGHTS (PREORDER: Node -> Left -> Right)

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

// SURPRISE FEATURE (CABIN CLASS + MEAL SERVICE)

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

// MAIN FUNCTION

int main()
{
    int choice;

    LoadFromFile();

    do
    {
        cout << endl;
        cout << " FLIGHT MANAGEMENT SYSTEM " << endl;

        cout << "1. Add New Flight" << endl;
        cout << "2. Search Flight by ID" << endl;
        cout << "3. Delete Flight by ID" << endl;
        cout << "4. Display All Flights" << endl;
        cout << "5. Calculate Duration and ETA" << endl;
        cout << "6. Surprise Feature (Cabin Class and Meal Service)" << endl;
        cout << "9. Modify Flight Status" << endl;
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

        case 0:
            SaveToFile();
            cout << "Program ended." << endl;
            break;

        default:
            cout << "Invalid choice!" << endl;
        }

    } while (choice != 0);

   
    root = NULL;

    return 0;
}