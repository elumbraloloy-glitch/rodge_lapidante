#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <ctime>
#include <iomanip>
#include <algorithm>
#include <random>
#include <chrono>
#include <direct.h>
#include <limits>
#include <ios>
#include <conio.h>

using namespace std;

// Helper function to print table separator
void print_line(int width) {
    cout << "+";
    for (int i = 0; i < width; ++i) cout << "-";
    cout << "+\n";
}

// Helper function to print table row
void print_table_row(const string& col1, const string& col2, const string& col3, const string& col4,
                     int w1 = 15, int w2 = 15, int w3 = 15, int w4 = 15) {
    cout << "| " << left << setw(w1) << col1
         << "| " << setw(w2) << col2
         << "| " << setw(w3) << col3
         << "| " << setw(w4) << col4 << "|\n";
}

// Hidden password input function
string get_hidden_password() {
    string password = "";
    char ch;
    while ((ch = _getch()) != '\r') {
        if (ch == '\b') {
            if (!password.empty()) {
                password.pop_back();
                cout << "\b \b";
            }
        } else {
            password.push_back(ch);
            cout << "*";
        }
    }
    cout << "\n";
    return password;
}

// Function to create directory if it doesn't exist
void ensure_directory_exists(const string& dir) {
    _mkdir(dir.c_str());
}

// File paths - Fixed directory
const string DATA_DIR = "C:\\Users\\USER\\Documents\\rodgelapidante\\system";
const string ROOMS_FILE = DATA_DIR + "\\rooms.txt";
const string GUESTS_FILE = DATA_DIR + "\\guests.txt";
const string BOOKINGS_FILE = DATA_DIR + "\\bookings.txt";
const string RECEIPTS_DIR = DATA_DIR + "\\receipts";

// Admin credentials
const string ADMIN_USERNAME = "admin";
const string ADMIN_PASSWORD = "adminpass";

// Room struct
struct Room {
    string room_number;
    string room_type;
    double price;
    bool available = true;
    string bed_type;
    int capacity;
    string description;
};

// Guest struct
struct Guest {
    string guest_id;
    string name;
    string contact;
    string password;
};

// Booking struct
struct Booking {
    string booking_id;
    string guest_id;
    string room_number;
    tm check_in;
    tm check_out;
    string status = "active";
};

// Forward declarations
void update_room_availability(vector<Room>& rooms, const vector<Booking>& bookings);
void save_receipt(const string& booking_id, const Guest& guest, const Booking& booking,
                  const Room& room, const string& action);
void guest_manage_booking(const Guest& guest, vector<Booking>& bookings, vector<Room>& rooms);

// Helper functions
vector<string> split(const string& s, char delimiter) {
    vector<string> tokens;
    string token;
    istringstream tokenStream(s);
    while (getline(tokenStream, token, delimiter)) {
        tokens.push_back(token);
    }
    return tokens;
}

bool parse_date(const string& date_str, tm& tm_out) {
    istringstream iss(date_str);
    iss >> get_time(&tm_out, "%Y-%m-%d");
    return !iss.fail();
}

string format_date(const tm& tm) {
    ostringstream oss;
    oss << put_time(&tm, "%Y-%m-%d");
    return oss.str();
}

time_t tm_to_time_t(const tm& tm) {
    struct tm temp = tm;
    return mktime(&temp);
}

bool check_availability(const string& room_number, const tm& check_in, const tm& check_out,
                        const vector<Booking>& bookings, const string& exclude_booking_id = "") {
    time_t in_time = tm_to_time_t(check_in);
    time_t out_time = tm_to_time_t(check_out);
    for (const auto& b : bookings) {
        if (b.room_number == room_number && b.status == "active" && b.booking_id != exclude_booking_id) {
            time_t b_in = tm_to_time_t(b.check_in);
            time_t b_out = tm_to_time_t(b.check_out);
            if (!(out_time <= b_in || in_time >= b_out)) {
                return false;
            }
        }
    }
    return true;
}

// Load data
vector<Room> load_rooms() {
    vector<Room> rooms;
    ifstream file(ROOMS_FILE);
    string line;
    int line_num = 0;
    while (getline(file, line)) {
        line_num++;
        if (line_num == 1) continue; // Skip header
        auto parts = split(line, '|');
        if (parts.size() == 4) {
            Room r;
            r.room_number = parts[0];
            r.room_type = parts[1];
            r.price = stod(parts[2]);
            r.available = (parts[3] == "1");
            rooms.push_back(r);
        }
    }
    file.close();
    return rooms;
}

vector<Guest> load_guests() {
    vector<Guest> guests;
    ifstream file(GUESTS_FILE);
    string line;
    while (getline(file, line)) {
        auto parts = split(line, '|');
        if (parts.size() == 4) {
            Guest g;
            g.guest_id = parts[0];
            g.name = parts[1];
            g.contact = parts[2];
            g.password = parts[3];
            guests.push_back(g);
        }
    }
    file.close();
    return guests;
}

vector<Booking> load_bookings() {
    vector<Booking> bookings;
    ifstream file(BOOKINGS_FILE);
    string line;
    while (getline(file, line)) {
        auto parts = split(line, '|');
        if (parts.size() == 6) {
            Booking b;
            b.booking_id = parts[0];
            b.guest_id = parts[1];
            b.room_number = parts[2];
            parse_date(parts[3], b.check_in);
            parse_date(parts[4], b.check_out);
            b.status = parts[5];
            bookings.push_back(b);
        }
    }
    file.close();
    return bookings;
}

// Save data
void save_rooms(const vector<Room>& rooms) {
    ofstream file(ROOMS_FILE);
    // Write header
    file << "ROOM_NUMBER|ROOM_TYPE|PRICE|AVAILABLE\n";
    for (const auto& r : rooms) {
        file << r.room_number << "|" << r.room_type << "|" << r.price << "|" << (r.available ? "1" : "0") << "\n";
    }
    file.close();
}

void save_guests(const vector<Guest>& guests) {
    ofstream file(GUESTS_FILE);
    for (const auto& g : guests) {
        file << g.guest_id << "|" << g.name << "|" << g.contact << "|" << g.password << "\n";
    }
    file.close();
}

void save_bookings(const vector<Booking>& bookings) {
    ofstream file(BOOKINGS_FILE);
    for (const auto& b : bookings) {
        file << b.booking_id << "|" << b.guest_id << "|" << b.room_number << "|"
             << format_date(b.check_in) << "|" << format_date(b.check_out) << "|" << b.status << "\n";
    }
    file.close();
}

// Generate simple pseudo-random ID
string generate_id() {
    auto now = chrono::high_resolution_clock::now().time_since_epoch().count();
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(0, 15);
    string id = to_string(now % 1000000000).substr(0, 4) + "_";
    for (int i = 0; i < 4; ++i) {
        id += "0123456789abcdef"[dis(gen)];
    }
    return id;
}

// Admin functions
void admin_add_room(vector<Room>& rooms) {
    string room_number;
    cout << "Enter room number: ";
    getline(cin >> ws, room_number);
    if (any_of(rooms.begin(), rooms.end(), [&](const Room& r){ return r.room_number == room_number; })) {
        cout << "Room number already exists.\n";
        return;
    }
    string room_type;
    cout << "Enter room type (single, double, suite): ";
    getline(cin >> ws, room_type);
    double price;
    cout << "Enter price per night: ";
    cin >> price;
    rooms.push_back({room_number, room_type, price, true});
    save_rooms(rooms);
    cout << "Room added successfully.\n";
}

void admin_edit_room(vector<Room>& rooms) {
    string room_number;
    cout << "Enter room number to edit: ";
    getline(cin >> ws, room_number);
    auto it = find_if(rooms.begin(), rooms.end(), [&](const Room& r){ return r.room_number == room_number; });
    if (it != rooms.end()) {
        string new_type;
        cout << "Enter new type (" << it->room_type << "): ";
        getline(cin >> ws, new_type);
        if (!new_type.empty()) it->room_type = new_type;
        double new_price = it->price;
        cout << "Enter new price (" << it->price << "): ";
        cin >> new_price;
        it->price = new_price;
        save_rooms(rooms);
        cout << "Room edited.\n";
    } else {
        cout << "Room not found.\n";
    }
}

void admin_delete_room(vector<Room>& rooms, const vector<Booking>& bookings) {
    string room_number;
    cout << "Enter room number to delete: ";
    getline(cin >> ws, room_number);
    if (any_of(bookings.begin(), bookings.end(), [&](const Booking& b){ return b.room_number == room_number && b.status == "active"; })) {
        cout << "Cannot delete room with active bookings.\n";
        return;
    }
    rooms.erase(remove_if(rooms.begin(), rooms.end(), [&](const Room& r){ return r.room_number == room_number; }), rooms.end());
    save_rooms(rooms);
    cout << "Room deleted.\n";
}

void admin_view_bookings(const vector<Booking>& bookings) {
    cout << "\n--- All Bookings ---\n";
    print_line(98);
    cout << "| " << left << setw(12) << "Booking ID"
         << "| " << setw(12) << "Guest ID"
         << "| " << setw(8) << "Room"
         << "| " << setw(12) << "Check-in"
         << "| " << setw(12) << "Check-out"
         << "| " << setw(10) << "Status" << "|\n";
    print_line(98);

    for (const auto& b : bookings) {
        cout << "| " << left << setw(12) << b.booking_id
             << "| " << setw(12) << b.guest_id
             << "| " << setw(8) << b.room_number
             << "| " << setw(12) << format_date(b.check_in)
             << "| " << setw(12) << format_date(b.check_out)
             << "| " << setw(10) << b.status << "|\n";
    }
    print_line(98);
}

void admin_manage_booking(vector<Booking>& bookings, vector<Room>& rooms) {
    string booking_id;
    cout << "Enter booking ID: ";
    getline(cin >> ws, booking_id);
    auto it = find_if(bookings.begin(), bookings.end(), [&](const Booking& b){ return b.booking_id == booking_id; });
    if (it != bookings.end()) {
        string action;
        cout << "Enter action (approve, cancel, modify): ";
        getline(cin >> ws, action);
        if (action == "approve") {
            it->status = "active";
        } else if (action == "cancel") {
            it->status = "canceled";
        } else if (action == "modify") {
            string new_in_str, new_out_str;
            cout << "New check-in (" << format_date(it->check_in) << "): ";
            getline(cin >> ws, new_in_str);
            tm new_in_tm = it->check_in;
            if (!new_in_str.empty() && !parse_date(new_in_str, new_in_tm)) {
                cout << "Invalid date.\n";
                return;
            }
            cout << "New check-out (" << format_date(it->check_out) << "): ";
            getline(cin >> ws, new_out_str);
            tm new_out_tm = it->check_out;
            if (!new_out_str.empty() && !parse_date(new_out_str, new_out_tm)) {
                cout << "Invalid date.\n";
                return;
            }
            if (tm_to_time_t(new_in_tm) < tm_to_time_t(new_out_tm)) {
                if (check_availability(it->room_number, new_in_tm, new_out_tm, bookings, booking_id)) {
                    it->check_in = new_in_tm;
                    it->check_out = new_out_tm;
                } else {
                    cout << "Date conflict.\n";
                    return;
                }
            } else {
                cout << "Invalid dates.\n";
                return;
            }
        }
        save_bookings(bookings);
        update_room_availability(rooms, bookings);
        cout << "Booking managed.\n";
    } else {
        cout << "Booking not found.\n";
    }
}

void admin_manage_guest(vector<Guest>& guests) {
    string guest_id;
    cout << "Enter guest ID: ";
    getline(cin >> ws, guest_id);
    auto it = find_if(guests.begin(), guests.end(), [&](const Guest& g){ return g.guest_id == guest_id; });
    if (it != guests.end()) {
        string new_name, new_contact;
        cout << "New name (" << it->name << "): ";
        getline(cin >> ws, new_name);
        if (!new_name.empty()) it->name = new_name;
        cout << "New contact (" << it->contact << "): ";
        getline(cin >> ws, new_contact);
        if (!new_contact.empty()) it->contact = new_contact;
        save_guests(guests);
        cout << "Guest updated.\n";
    } else {
        cout << "Guest not found.\n";
    }
}

void admin_inventory(const vector<Room>& rooms, const vector<Booking>& bookings) {
    int total_rooms = rooms.size();
    int occupied = 0;
    for (const auto& r : rooms) {
        if (!r.available) ++occupied;
    }
    double occupancy = total_rooms ? (static_cast<double>(occupied) / total_rooms * 100) : 0;
    cout << "Occupancy: " << fixed << setprecision(2) << occupancy << "%\n";
    cout << "Total Rooms: " << total_rooms << "\n";
    cout << "Occupied Rooms: " << occupied << "\n";
    cout << "Available Rooms: " << (total_rooms - occupied) << "\n\n";

    cout << "--- Room Inventory ---\n";
    print_line(68);
    print_table_row("Room Number", "Room Type", "Price/Night", "Status");
    print_line(68);
    for (const auto& r : rooms) {
        ostringstream price_str;
        price_str << fixed << setprecision(2) << r.price;
        print_table_row(r.room_number, r.room_type, price_str.str(),
                      (r.available ? "Available" : "Occupied"));
    }
    print_line(68);
}

// Guest functions
string guest_register(vector<Guest>& guests) {
    string name, contact, password;
    cout << "Enter name: ";
    getline(cin >> ws, name);
    cout << "Enter contact: ";
    getline(cin >> ws, contact);
    cout << "Enter password: ";
    password = get_hidden_password();
    string guest_id = generate_id();
    guests.push_back({guest_id, name, contact, password});
    save_guests(guests);
    cout << "Registered. Your ID: " << guest_id << "\n";
    return guest_id;
}

pair<Guest*, bool> universal_login(vector<Guest>& guests) {
    string username, password;
    cout << "Enter username/ID: ";
    getline(cin >> ws, username);
    cout << "Enter password: ";
    password = get_hidden_password();

    // Check if admin
    if (username == ADMIN_USERNAME && password == ADMIN_PASSWORD) {
        return make_pair(nullptr, true); // nullptr indicates admin, true = success
    }

    // Check if guest
    auto it = find_if(guests.begin(), guests.end(), [&](const Guest& g){
        return g.guest_id == username && g.password == password;
    });

    if (it != guests.end()) {
        return make_pair(&(*it), false); // guest pointer, false = guest
    }

    cout << "Invalid credentials.\n";
    return make_pair(nullptr, false);
}

void browse_rooms(const vector<Room>& rooms, const vector<Booking>& bookings) {
    string filter_type;
    cout << "Filter by type (single/double/suite or leave blank for all): ";
    getline(cin >> ws, filter_type);

    cout << "\n";
    print_line(68);
    print_table_row("Room Number", "Room Type", "Price/Night", "Status");
    print_line(68);

    bool found = false;
    for (const auto& r : rooms) {
        if (!filter_type.empty() && r.room_type != filter_type) continue;

        found = true;
        ostringstream price_str;
        price_str << fixed << setprecision(2) << r.price;
        print_table_row(r.room_number, r.room_type, price_str.str(),
                      (r.available ? "Available" : "Occupied"));
    }
    print_line(68);

    if (!found) {
        cout << "No rooms found matching your criteria.\n";
    }
}

void guest_book_room(const Guest& guest, vector<Room>& rooms, vector<Booking>& bookings) {
    string category;
    cout << "Select room category (single/double/suite): ";
    getline(cin >> ws, category);

    vector<Room> available_rooms;
    for (const auto& r : rooms) {
        if (r.room_type == category && r.available) {
            available_rooms.push_back(r);
        }
    }

    if (available_rooms.empty()) {
        cout << "No available rooms in this category.\n";
        return;
    }

    cout << "\nAvailable rooms in " << category << " category:\n";
    print_line(50);
    print_table_row("Room Number", "Room Type", "Price/Night", "Status");
    print_line(50);
    for (const auto& r : available_rooms) {
        ostringstream price_str;
        price_str << fixed << setprecision(2) << r.price;
        print_table_row(r.room_number, r.room_type, price_str.str(),
                        (r.available ? "Available" : "Occupied"));
    }
    print_line(50);

    string room_number, check_in_str, check_out_str;
    cout << "Enter room number to book: ";
    getline(cin >> ws, room_number);
    cout << "Check-in (YYYY-MM-DD): ";
    getline(cin >> ws, check_in_str);
    cout << "Check-out (YYYY-MM-DD): ";
    getline(cin >> ws, check_out_str);

    tm check_in_tm = {}, check_out_tm = {};
    if (!parse_date(check_in_str, check_in_tm) || !parse_date(check_out_str, check_out_tm)) {
        cout << "Invalid dates.\n";
        return;
    }

    time_t now_t = time(nullptr);
    tm* local_now = localtime(&now_t);
    if (tm_to_time_t(check_in_tm) <= tm_to_time_t(*local_now) || tm_to_time_t(check_in_tm) >= tm_to_time_t(check_out_tm)) {
        cout << "Invalid dates (check-in must be future and before check-out).\n";
        return;
    }

    auto room_it = find_if(rooms.begin(), rooms.end(), [&](const Room& r){ return r.room_number == room_number; });
    if (room_it != rooms.end()) {
        if (!room_it->available) {
            cout << "The room is occupied.\n";
            return;
        }
        if (check_availability(room_number, check_in_tm, check_out_tm, bookings)) {
            string booking_id = generate_id();
            bookings.push_back({booking_id, guest.guest_id, room_number, check_in_tm, check_out_tm});
            save_bookings(bookings);
            update_room_availability(rooms, bookings);

            system("cls");
            cout << "\n========================================\n";
            cout << "           BOOKING RECEIPT\n";
            cout << "========================================\n";
            cout << "Booking ID: " << booking_id << "\n";
            cout << "Guest Name: " << guest.name << "\n";
            cout << "Guest ID: " << guest.guest_id << "\n";
            cout << "Room Number: " << room_number << "\n";
            cout << "Room Type: " << room_it->room_type << "\n";
            cout << "Price per Night: " << fixed << setprecision(2) << room_it->price << "\n";
            cout << "Check-in: " << check_in_str << "\n";
            cout << "Check-out: " << check_out_str << "\n";
            time_t in_time = tm_to_time_t(check_in_tm);
            time_t out_time = tm_to_time_t(check_out_tm);
            double nights = difftime(out_time, in_time) / (60 * 60 * 24);
            double total = nights * room_it->price;
            cout << "Total Nights: " << nights << "\n";
            cout << "Total Amount: " << fixed << setprecision(2) << total << "\n";
            cout << "========================================\n";

            save_receipt(booking_id, guest, bookings.back(), *room_it, "BOOKED");
            cout << "\nReceipt saved to file!\n";
        } else {
            cout << "Room not available for those dates.\n";
        }
    } else {
        cout << "Room not found.\n";
    }
}

void guest_view_history(const Guest& guest, const vector<Booking>& bookings, const vector<Room>& rooms) {
    bool has_bookings = false;

    cout << "\n--- Your Booking History ---\n";
    print_line(98);
    cout << "| " << left << setw(12) << "Booking ID"
         << "| " << setw(8) << "Room"
         << "| " << setw(12) << "Check-in"
         << "| " << setw(12) << "Check-out"
         << "| " << setw(10) << "Status"
         << "| " << setw(12) << "Total" << "|\n";
    print_line(98);

    for (const auto& b : bookings) {
        if (b.guest_id == guest.guest_id) {
            has_bookings = true;
            string total_str = "";
            if (b.status == "active") {
                time_t in_time = tm_to_time_t(b.check_in);
                time_t out_time = tm_to_time_t(b.check_out);
                double nights = difftime(out_time, in_time) / (60 * 60 * 24);
                auto room_it = find_if(rooms.begin(), rooms.end(), [&](const Room& r){ return r.room_number == b.room_number; });
                double price = (room_it != rooms.end()) ? room_it->price : 0;
                double total = nights * price;
                ostringstream oss;
                oss << "$" << fixed << setprecision(2) << total;
                total_str = oss.str();
            }

            cout << "| " << left << setw(12) << b.booking_id
                 << "| " << setw(8) << b.room_number
                 << "| " << setw(12) << format_date(b.check_in)
                 << "| " << setw(12) << format_date(b.check_out)
                 << "| " << setw(10) << b.status
                 << "| " << setw(12) << total_str << "|\n";
        }
    }
    print_line(98);

    if (!has_bookings) {
        cout << "No bookings found.\n";
    }
}

void guest_manage_booking(const Guest& guest, vector<Booking>& bookings, vector<Room>& rooms) {
    string booking_id;
    cout << "Enter booking ID to manage: ";
    getline(cin >> ws, booking_id);
    auto it = find_if(bookings.begin(), bookings.end(), [&](const Booking& b){ return b.booking_id == booking_id && b.guest_id == guest.guest_id; });
    if (it != bookings.end()) {
        cout << "Current status: " << it->status << "\n";
        string action;
        cout << "Enter action (cancel, modify): ";
        getline(cin >> ws, action);
        if (action == "cancel") {
            if (it->status == "active") {
                time_t in_time = tm_to_time_t(it->check_in);
                time_t out_time = tm_to_time_t(it->check_out);
                double nights = difftime(out_time, in_time) / (60 * 60 * 24);
                auto room_it = find_if(rooms.begin(), rooms.end(), [&](const Room& r){ return r.room_number == it->room_number; });
                double total = 0;
                string action_receipt = "CANCELED";
                if (room_it != rooms.end()) {
                    total = nights * room_it->price;
                    save_receipt(booking_id, guest, *it, *room_it, action_receipt);
                }
                it->status = "canceled";
                save_bookings(bookings);
                update_room_availability(rooms, bookings);
                cout << "Booking canceled. Receipt saved.\n";
            } else {
                cout << "Cannot cancel non-active booking.\n";
            }
        } else if (action == "modify") {
            string new_in_str, new_out_str;
            cout << "New check-in (" << format_date(it->check_in) << "): ";
            getline(cin >> ws, new_in_str);
            tm new_in_tm = it->check_in;
            if (!new_in_str.empty() && !parse_date(new_in_str, new_in_tm)) {
                cout << "Invalid date.\n";
                return;
            }
            cout << "New check-out (" << format_date(it->check_out) << "): ";
            getline(cin >> ws, new_out_str);
            tm new_out_tm = it->check_out;
            if (!new_out_str.empty() && !parse_date(new_out_str, new_out_tm)) {
                cout << "Invalid date.\n";
                return;
            }
            time_t new_in_t = tm_to_time_t(new_in_tm);
            time_t new_out_t = tm_to_time_t(new_out_tm);
            if (new_in_t < new_out_t) {
                time_t now_t = time(nullptr);
                tm* local_now = localtime(&now_t);
                if (new_in_t > tm_to_time_t(*local_now)) {
                    if (check_availability(it->room_number, new_in_tm, new_out_tm, bookings, booking_id)) {
                        it->check_in = new_in_tm;
                        it->check_out = new_out_tm;
                        save_bookings(bookings);
                        update_room_availability(rooms, bookings);
                        auto room_it = find_if(rooms.begin(), rooms.end(), [&](const Room& r){ return r.room_number == it->room_number; });
                        if (room_it != rooms.end()) {
                            save_receipt(booking_id, guest, *it, *room_it, "MODIFIED");
                        }
                        cout << "Booking modified. Receipt saved.\n";
                    } else {
                        cout << "Dates not available.\n";
                    }
                } else {
                    cout << "Check-in must be in the future.\n";
                }
            } else {
                cout << "Invalid dates (check-in must be before check-out).\n";
            }
        } else {
            cout << "Invalid action.\n";
        }
    } else {
        cout << "Booking not found or does not belong to you.\n";
    }
}

// Save receipt to file
void save_receipt(const string& booking_id, const Guest& guest, const Booking& booking,
                  const Room& room, const string& action) {
    _mkdir(RECEIPTS_DIR.c_str());

    string filename = RECEIPTS_DIR + "\\receipt_" + booking_id + ".txt";
    ofstream file(filename);

    if (file.is_open()) {
        time_t now_t = time(nullptr);
        tm* local_now = localtime(&now_t);

        file << "========================================\n";
        file << "      HOTEL ACCOMMODATION SYSTEM\n";
        file << "           RECEIPT\n";
        file << "========================================\n\n";

        file << "Action: " << action << "\n";
        file << "Receipt Date: " << put_time(local_now, "%Y-%m-%d %H:%M:%S") << "\n\n";

        file << "----------------------------------------\n";
        file << "BOOKING INFORMATION\n";
        file << "----------------------------------------\n";
        file << "Booking ID: " << booking.booking_id << "\n";
        file << "Status: " << booking.status << "\n\n";

        file << "----------------------------------------\n";
        file << "GUEST INFORMATION\n";
        file << "----------------------------------------\n";
        file << "Guest Name: " << guest.name << "\n";
        file << "Guest ID: " << guest.guest_id << "\n";
        file << "Contact: " << guest.contact << "\n\n";

        file << "----------------------------------------\n";
        file << "ROOM INFORMATION\n";
        file << "----------------------------------------\n";
        file << "Room Number: " << room.room_number << "\n";
        file << "Room Type: " << room.room_type << "\n";
        file << "Price per Night: " << fixed << setprecision(2) << room.price << "\n\n";

        file << "----------------------------------------\n";
        file << "STAY DETAILS\n";
        file << "----------------------------------------\n";
        file << "Check-in Date: " << format_date(booking.check_in) << "\n";
        file << "Check-out Date: " << format_date(booking.check_out) << "\n";

        time_t in_time = tm_to_time_t(booking.check_in);
        time_t out_time = tm_to_time_t(booking.check_out);
        double nights = difftime(out_time, in_time) / (60 * 60 * 24);
        double total = nights * room.price;

        file << "Total Nights: " << nights << "\n";
        file << "\n----------------------------------------\n";
        file << "PAYMENT SUMMARY\n";
        file << "----------------------------------------\n";
        file << "Subtotal: " << fixed << setprecision(2) << total << "\n";
        file << "Total Amount: " << fixed << setprecision(2) << total << "\n";

        file << "\n========================================\n";
        file << "Thank you for choosing our hotel!\n";
        file << "========================================\n";

        file.close();
    }
}

// Update room availability
void update_room_availability(vector<Room>& rooms, const vector<Booking>& bookings) {
    time_t now_t = time(nullptr);
    tm* local_now = localtime(&now_t);
    for (auto& r : rooms) {
        r.available = true;
        for (const auto& b : bookings) {
            if (b.room_number == r.room_number && b.status == "active") {
                time_t b_in = tm_to_time_t(b.check_in);
                time_t b_out = tm_to_time_t(b.check_out);
                time_t now_time = tm_to_time_t(*local_now);
                if (b_in <= now_time && now_time < b_out) {
                    r.available = false;
                    break;
                }
            }
        }
    }
    save_rooms(rooms);
}

// Dashboards
void admin_dashboard(vector<Room>& rooms, vector<Guest>& guests, vector<Booking>& bookings) {
    while (true) {
        system("cls");
        cout << "\n========== Admin Dashboard ==========\n";
        cout << "1. Add room\n2. Edit room\n3. Delete room\n4. View all rooms\n";
        cout << "5. View bookings\n6. Manage booking\n7. Manage guest\n";
        cout << "8. View inventory\n9. Logout\n";
        cout << "=====================================\n";
        string choice;
        cout << "Choose: ";
        getline(cin >> ws, choice);
        if (choice == "1") admin_add_room(rooms);
        else if (choice == "2") admin_edit_room(rooms);
        else if (choice == "3") admin_delete_room(rooms, bookings);
        else if (choice == "4") {
            cout << "\n--- All Rooms ---\n";
            print_line(68);
            print_table_row("Room Number", "Room Type", "Price/Night", "Status");
            print_line(68);
            for (const auto& r : rooms) {
                ostringstream price_str;
                price_str << fixed << setprecision(2) << r.price;
                print_table_row(r.room_number, r.room_type, price_str.str(),
                              (r.available ? "Available" : "Occupied"));
            }
            print_line(68);
        }
        else if (choice == "5") admin_view_bookings(bookings);
        else if (choice == "6") admin_manage_booking(bookings, rooms);
        else if (choice == "7") admin_manage_guest(guests);
        else if (choice == "8") admin_inventory(rooms, bookings);
        else if (choice == "9") break;
        else cout << "Invalid choice.\n";

        cout << "\nPress Enter to continue...";
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

void guest_dashboard(const Guest& guest, vector<Room>& rooms, vector<Booking>& bookings) {
    while (true) {
        system("cls");
        cout << "\nGuest Dashboard:\n";
        cout << "1. Browse rooms\n2. Book room\n3. Cancel/Modify booking\n";
        cout << "4. View history and receipts\n5. Logout\n";
        string choice;
        cout << "Choose: ";
        getline(cin >> ws, choice);
        if (choice == "1") browse_rooms(rooms, bookings);
        else if (choice == "2") guest_book_room(guest, rooms, bookings);
        else if (choice == "3") guest_manage_booking(guest, bookings, rooms);
        else if (choice == "4") guest_view_history(guest, bookings, rooms);
        else if (choice == "5") break;
        else cout << "Invalid choice.\n";

        cout << "\nPress Enter to continue...";
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

// Main
int main() {
    // Ensure data directories exist
    ensure_directory_exists(DATA_DIR);
    ensure_directory_exists(RECEIPTS_DIR);

    vector<Room> rooms = load_rooms();

    // If rooms.txt is empty, show message to user
    if (rooms.empty()) {
        system("cls");
        cout << "\n================================================\n";
        cout << "       HOTEL ACCOMMODATION SYSTEM\n";
        cout << "================================================\n";
        cout << "\nWARNING: No rooms found!\n";
        cout << "\nPlease populate the rooms.txt file with room data.\n";
        cout << "File location: " << ROOMS_FILE << "\n\n";
        cout << "Format (pipe-separated):\n";
        cout << "ROOM_NUMBER|ROOM_TYPE|PRICE|AVAILABLE\n";
        cout << "Example:\n";
        cout << "101|single|1500|1\n";
        cout << "201|double|2500|1\n";
        cout << "301|suite|4500|1\n\n";
        cout << "Press Enter to exit...";
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return 0;
    }

    vector<Guest> guests = load_guests();
    vector<Booking> bookings = load_bookings();
    update_room_availability(rooms, bookings);

    while (true) {
        system("cls");
        cout << "\nHotel Accommodation System:\n";
        cout << "1. Login\n2. Register\n3. Exit\n";
        string choice;
        cout << "Choose: ";
        getline(cin >> ws, choice);
        if (choice == "1") {
            auto result = universal_login(guests);
            if (result.second) {
                // Admin login successful
                admin_dashboard(rooms, guests, bookings);
            } else if (result.first != nullptr) {
                // Guest login successful
                guest_dashboard(*result.first, rooms, bookings);
            } else {
                cout << "\nPress Enter to continue...";
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }
        } else if (choice == "2") {
            guest_register(guests);
            cout << "\nPress Enter to continue...";
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        } else if (choice == "3") {
            break;
        } else {
            cout << "Invalid choice.\n";
            cout << "\nPress Enter to continue...";
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }
    return 0;
}
