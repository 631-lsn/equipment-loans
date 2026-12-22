#include <iostream>
#include <fstream>
#include <string>
#include <vector>
using namespace std;

class EquipmentItem {
private:
    string id;
    string name;
    int stock;
    int total;
public:
    EquipmentItem(string itemId, string itemName, int amount)
        : id(itemId), name(itemName), stock(amount), total(amount) {}

    string getId() const { return id; }
    string getName() const { return name; }
    int getStock() const { return stock; }
    int getTotal() const { return total; }

    bool borrow(int quantity) {
        if (quantity <= 0 || quantity > stock) return false;
        stock -= quantity;
        return true;
    }

    bool giveBack(int quantity) {
        if (quantity <= 0 || stock + quantity > total) return false;
        stock += quantity;
        return true;
    }
};

class EquipmentInventory {
private:
    vector<EquipmentItem> items;

    EquipmentItem* findItem(const string& id) {
        for (int i = 0; i < static_cast<int>(items.size()); i++) {
            if (items[i].getId() == id) return &items[i];
        }
        return nullptr;
    }

public:
    void addItem(const EquipmentItem& item) { items.push_back(item); }

    void showAll() const {
        cout << "\nID\tName\tAvailable/Total\n";
        for (int i = 0; i < static_cast<int>(items.size()); i++) {
            cout << items[i].getId() << "\t" << items[i].getName()
                 << "\t" << items[i].getStock() << "/" << items[i].getTotal() << "\n";
        }
    }

    bool borrowItem(const string& id, int quantity) {
        EquipmentItem* item = findItem(id);
        return item != nullptr && item->borrow(quantity);
    }

    bool returnItem(const string& id, int quantity) {
        EquipmentItem* item = findItem(id);
        return item != nullptr && item->giveBack(quantity);
    }

    void findLowStock(int limit) const {
        cout << "\nItems with stock <= " << limit << ":\n";
        for (int i = 0; i < static_cast<int>(items.size()); i++) {
            if (items[i].getStock() <= limit)
                cout << items[i].getId() << " - " << items[i].getName()
                     << " (" << items[i].getStock() << " left)\n";
        }
    }

    bool save(const string& filename) const {
        ofstream file(filename);
        if (!file) return false;
        for (int i = 0; i < static_cast<int>(items.size()); i++) {
            file << items[i].getId() << " " << items[i].getName() << " "
                 << items[i].getStock() << " " << items[i].getTotal() << "\n";
        }
        return true;
    }

    bool load(const string& filename) {
        ifstream file(filename);
        if (!file) return false;
        items.clear();
        string id, name;
        int stock, total;
        while (file >> id >> name >> stock >> total) {
            EquipmentItem item(id, name, total);
            int borrowed = total - stock;
            if (borrowed > 0) item.borrow(borrowed);
            items.push_back(item);
        }
        return !items.empty();
    }
};

void printResult(bool success) {
    cout << (success ? "Accepted" : "Rejected") << "\n";
}

int main() {
    EquipmentInventory inventory;
    inventory.addItem(EquipmentItem("CAM1", "Camera", 5));
    inventory.addItem(EquipmentItem("MIC1", "Microphone", 3));
    inventory.addItem(EquipmentItem("TRI1", "Tripod", 4));

    while (true) {
        cout << "\n=== Equipment Loans ===\n"
             << "1. Show inventory\n2. Borrow equipment\n3. Return equipment\n"
             << "4. Find low stock\n5. Save\n6. Load\n0. Exit\nChoice: ";
        int choice;
        if (!(cin >> choice) || choice == 0) break;
        switch (choice) {
        case 1:
            inventory.showAll();
            break;
        case 2: {
            string id; int quantity;
            cout << "Enter ID and quantity: "; cin >> id >> quantity;
            printResult(inventory.borrowItem(id, quantity));
            break;
        }
        case 3: {
            string id; int quantity;
            cout << "Enter ID and quantity: "; cin >> id >> quantity;
            printResult(inventory.returnItem(id, quantity));
            break;
        }
        case 4: {
            int limit; cout << "Enter stock limit: "; cin >> limit;
            inventory.findLowStock(limit);
            break;
        }
        case 5:
            printResult(inventory.save("equipment_data.txt"));
            break;
        case 6:
            printResult(inventory.load("equipment_data.txt"));
            break;
        default:
            cout << "Unknown choice.\n";
        }
    }
    return 0;
}
