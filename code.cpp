#include <iostream>
#include <iomanip>
#include <cstring>  // For string handling
#include <cmath>    // For renewable math
#include <fstream>  // For file operations (phase 4)

using namespace std;

const int MAX_GENS = 10;
const int MAX_LOADS = 20;

struct Generator { // struct is a function that allows us to create a custom data type that can hold multiple related variables. In this case, we are defining a struct called Generator that will hold information about a power generator in our power grid monitoring system.
    int id;
    char name[30];
    char type; // T=Thermal, H=Hydro, S=Solar, W=Wind
    double maxCapacity;
    double minCapacity;
    double currentOutput;
    double fuelCost;
    double hourlyOutput[24]; // This array will hold the output of the generator for each hour of the day, which is essential for our Phase 2 simulation where we analyze hourly generation profiles.
    bool isOnline;
};

struct Load {
    int id;
    char name[30];
    int priority; // 1 (highest) to 5 (lowest)
    double consumption[24]; // This array will hold the power consumption of the load for each hour of the day, which is crucial for our Phase 2 simulation where we analyze hourly demand profiles.
    bool isCritical;
    bool isActive;
    double powerFactor;
};

struct PowerGrid {
    Generator generators[MAX_GENS];
    Load loads[MAX_LOADS];
    int numGenerators;
    int numLoads;
    double hourlyGeneration[24]; // This array will store the total generation for each hour, calculated in Phase 2 based on the hourly profiles of the generators.
    double hourlyDemand[24];     // This array will store the total demand for each hour, calculated in Phase 2 based on the hourly profiles of the loads.
    double hourlyBalance[24];    // This array will store the net power balance for each hour, calculated as Generation - Demand - Losses, which is essential for analyzing the performance of the grid in Phase 2.
    double transmissionLoss;     // This variable represents the percentage of power lost during transmission. In Phase 2, we will use this to calculate the net power balance more accurately by accounting for losses in the system.
};

// ============================================================
// --- PHASE 1 FUNCTIONS ---
// ============================================================

void initializeGrid(PowerGrid* grid) {
    grid->numGenerators = 0;
    grid->numLoads = 0;
    grid->transmissionLoss = 0.05;
    for (int i = 0; i < 24; i++) {
        grid->hourlyGeneration[i] = 0.0;
        grid->hourlyDemand[i] = 0.0;
        grid->hourlyBalance[i] = 0.0;
    }
}

void addGenerator(PowerGrid* grid, Generator gen) {
    if (grid->numGenerators < MAX_GENS) {
        grid->generators[grid->numGenerators] = gen;
        grid->numGenerators++;
    }
}

void addLoad(PowerGrid* grid, Load load) {
    if (grid->numLoads < MAX_LOADS) {
        grid->loads[grid->numLoads] = load;
        grid->numLoads++;
    }
}

// Removes a generator by ID, shifts remaining generators down
void removeGenerator(PowerGrid* grid, int id) {
    int index = -1;
    for (int i = 0; i < grid->numGenerators; i++) { // Find the generator with matching ID
        if (grid->generators[i].id == id) { index = i; break; }
    }
    if (index == -1) { cout << "Generator with ID " << id << " not found.\n"; return; }
    for (int i = index; i < grid->numGenerators - 1; i++) // Shift all generators left by one
        grid->generators[i] = grid->generators[i + 1];
    grid->numGenerators--;
    cout << "Generator removed successfully.\n";
}

// Removes a load by ID, shifts remaining loads down
void removeLoad(PowerGrid* grid, int id) {
    int index = -1;
    for (int i = 0; i < grid->numLoads; i++) { // Find the load with matching ID
        if (grid->loads[i].id == id) { index = i; break; }
    }
    if (index == -1) { cout << "Load with ID " << id << " not found.\n"; return; }
    for (int i = index; i < grid->numLoads - 1; i++) // Shift all loads left by one
        grid->loads[i] = grid->loads[i + 1];
    grid->numLoads--;
    cout << "Load removed successfully.\n";
}

// Displays all generators in a formatted table
void displayGenerators(PowerGrid grid) {
    if (grid.numGenerators == 0) { cout << "No generators added yet.\n"; return; }
    cout << "\n================= GENERATOR STATUS =================" << endl;
    cout << left << setw(5)  << "ID"
         << setw(20) << "Name"
         << setw(6)  << "Type"
         << setw(12) << "Max(MW)"
         << setw(12) << "Output(MW)"
         << setw(10) << "Status"
         << "Cost($/MWh)" << endl;
    cout << "--------------------------------------------------------------------" << endl;
    double totalCapacity = 0, totalOutput = 0;
    for (int i = 0; i < grid.numGenerators; i++) {
        Generator g = grid.generators[i];
        double avgOutput = 0;
        for (int h = 0; h < 24; h++) avgOutput += g.hourlyOutput[h];
        avgOutput /= 24; // Average output across 24 hours
        cout << left << setw(5)  << g.id
             << setw(20) << g.name
             << setw(6)  << g.type
             << setw(12) << fixed << setprecision(1) << g.maxCapacity
             << setw(12) << avgOutput
             << setw(10) << (g.isOnline ? "ONLINE" : "OFFLINE")
             << g.fuelCost << endl;
        totalCapacity += g.maxCapacity;
        totalOutput   += avgOutput;
    }
    cout << "--------------------------------------------------------------------" << endl;
    cout << "Total Capacity: " << fixed << setprecision(1) << totalCapacity
         << " MW   Total Output: " << totalOutput << " MW" << endl;
    cout << "====================================================================\n" << endl;
}

// Displays all loads in a formatted table
void displayLoads(PowerGrid grid) {
    if (grid.numLoads == 0) { cout << "No loads added yet.\n"; return; }
    cout << "\n================= LOAD STATUS =================" << endl;
    cout << left << setw(5)  << "ID"
         << setw(20) << "Name"
         << setw(10) << "Priority"
         << setw(14) << "Avg Cons(MW)"
         << setw(10) << "Critical"
         << "Status" << endl;
    cout << "------------------------------------------------------------" << endl;
    for (int i = 0; i < grid.numLoads; i++) {
        Load l = grid.loads[i];
        double avgCons = 0;
        for (int h = 0; h < 24; h++) avgCons += l.consumption[h];
        avgCons /= 24; // Average consumption across 24 hours
        cout << left << setw(5)  << l.id
             << setw(20) << l.name
             << setw(10) << l.priority
             << setw(14) << fixed << setprecision(1) << avgCons
             << setw(10) << (l.isCritical ? "YES" : "NO")
             << (l.isActive ? "ACTIVE" : "SHED") << endl;
    }
    cout << "------------------------------------------------------------\n" << endl;
}

// ============================================================
// --- PHASE 2 FUNCTIONS ---
// ============================================================

// Calculates the sum of all online generators for a specific hour
double calcTotalGeneration(PowerGrid grid, int hour) {
    double total = 0;
    for (int i = 0; i < grid.numGenerators; i++) {
        if (grid.generators[i].isOnline) {
            total += grid.generators[i].hourlyOutput[hour];
        }
    }
    return total;
}

// Calculates total demand from active loads
double calcTotalDemand(PowerGrid grid, int hour) {
    double total = 0;
    for (int i = 0; i < grid.numLoads; i++) {
        if (grid.loads[i].isActive) {
            total += grid.loads[i].consumption[hour];
        }
    }
    return total;
}

// Calculates Net Power: Generation - Demand - Losses
double calcNetPower(PowerGrid grid, int hour) {
    double gen = grid.hourlyGeneration[hour];
    double dem = grid.hourlyDemand[hour];
    double losses = gen * grid.transmissionLoss; // Losses = Generation * 0.05
    return gen - dem - losses;
}

// Runs the simulation for a full 24-hour period
void run24HourSimulation(PowerGrid* grid) {
    for (int h = 0; h < 24; h++) {
        grid->hourlyGeneration[h] = calcTotalGeneration(*grid, h);
        grid->hourlyDemand[h] = calcTotalDemand(*grid, h);
        grid->hourlyBalance[h] = calcNetPower(*grid, h);
    }

    // Display the 24-hour summary table
    cout << "\n============== 24-HOUR SIMULATION RESULTS ==============" << endl;
    cout << left << setw(6) << "Hour" << setw(10) << "Gen(MW)" << setw(12) << "Demand(MW)"
         << setw(10) << "Loss(MW)" << setw(10) << "Net(MW)" << "Status" << endl;
    cout << "------------------------------------------------------------" << endl;

    for (int h = 0; h < 24; h++) {
        double loss = grid->hourlyGeneration[h] * grid->transmissionLoss;
        // Format hour as 2-digit string (e.g. "00", "09", "23") to avoid column shift
        char hourStr[4];
        if (h < 10) { hourStr[0] = '0'; hourStr[1] = ('0' + h); hourStr[2] = '\0'; }
        else        { hourStr[0] = ('0' + h/10); hourStr[1] = ('0' + h%10); hourStr[2] = '\0'; }
        cout << left << setw(6)  << hourStr
             << setw(10) << fixed << setprecision(1) << grid->hourlyGeneration[h]
             << setw(12) << grid->hourlyDemand[h]
             << setw(10) << loss
             << setw(10) << grid->hourlyBalance[h]
             << (grid->hourlyBalance[h] >= 0 ? "OK" : "SHED") << endl;
    }
}

// ============================================================
// --- PHASE 3 FUNCTION DECLARATIONS ---
// ============================================================
void shedLoads(PowerGrid* grid, double excessDemand, int hour);
void restoreLoad(PowerGrid* grid, double availablePower, int hour);
double calcLoadFactor(PowerGrid grid);
double calcDiversityFactor(PowerGrid grid);
double calcReserveMargin(PowerGrid grid, int hour);
void generateAlerts(PowerGrid grid, int hour);
void dispatchGenerators(PowerGrid* grid, double requiredPower);

// ============================================================
// --- PHASE 4 FUNCTION DECLARATIONS ---
// ============================================================
double getTariff(int hour); // returns the electricity tariff rate in dollars per kWh for a given hour based on low, rising, peak, evening and drop demand periods

double calcLoadEnergyCost(Load load, double tariff[]); // calculates the total 24-hour energy bill for a single load by multiplying hourly consumption by the applicable tariff

double calcTotalRevenue(PowerGrid grid); // sums revenue across all hours based on power actually delivered — if generation is less than demand, revenue is scaled down

double calcGenerationCost(PowerGrid grid); // calculates total fuel cost by multiplying each generator's hourly output by its fuel cost across all 24 hours

double findPeakDemand(PowerGrid grid); // scans all 24 hours and returns the highest total demand value found

double findMinDemand(PowerGrid grid); // scans all 24 hours and returns the lowest total demand value found

double calcAverageDemand(PowerGrid grid); // sums all 24 hours of demand and divides by 24 to return the daily average

int    findPeakHour(PowerGrid grid); // returns the hour number (0–23) at which total demand is at its highest

double calcTotalEnergy(PowerGrid grid); // sums all hourly generation values to return total energy produced in MWh over 24 hours

void   generateDailyReport(PowerGrid grid); // prints a full economic and reliability report to the console including energy summary, costs, revenue, profit and alerts

void   saveGridConfig(PowerGrid grid, const char* filename); // writes all current generator and load data including hourly profiles to a formatted text file for later reloading

PowerGrid loadGridConfig(const char* filename); // reads a previously saved grid configuration file and reconstructs the full PowerGrid with all generators and loads

void   exportDailyReport(PowerGrid grid, const char* filename); // saves complete daily report including hourly detail table, economics & alerts to a text file

// ============================================================
// --- MENU LOOP (main) ---
// ============================================================

int main() {
    PowerGrid myGrid;
    initializeGrid(&myGrid);
    int choice = -1;

    while (choice != 0) {
        cout << "\n================================================================" << endl;
        cout << "POWER GRID MONITORING SYSTEM v1.0" << endl;
        cout << "MAIN MENU (PHASE 1, 2, 3 & 4):" << endl;
        cout << "----------------------------------------------------------" << endl;
        cout << "SYSTEM CONFIGURATION" << endl;
        cout << "1. Add Generator          2. Add Load" << endl;
        cout << "3. Remove Generator       4. Remove Load" << endl;
        cout << "5. Display All Generators 6. Display All Loads" << endl;
        cout << "7. Set Generator Profile  8. Set Load Profile" << endl;
        cout << "11. Dispatch Generators (Merit Order)" << endl;
        cout << "----------------------------------------------------------" << endl;
        cout << "SIMULATION" << endl;
        cout << "9.  Run Single Hour Simulation" << endl;
        cout << "10. Run 24-Hour Simulation" << endl;
        cout << "----------------------------------------------------------" << endl;
        cout << "LOAD MANAGEMENT" << endl;
        cout << "12. Manual Load Shedding" << endl;
        cout << "13. Restore Shed Loads" << endl;
        cout << "14. View Load Priority List" << endl;
        cout << "----------------------------------------------------------" << endl;
        cout << "ANALYSIS & REPORTS" << endl;
        cout << "15. Calculate Load Factor" << endl;
        cout << "16. Calculate Reserve Margin" << endl;
        cout << "24. Calculate Diversity Factor" << endl;
        cout << "17. Generate Alerts (single hour)" << endl;
        cout << "23. Generate Alerts for ALL 24 Hours" << endl;
        cout << "18. Calculate Energy Costs" << endl;
        cout << "19. Generate Daily Report" << endl;
        cout << "----------------------------------------------------------" << endl;
        cout << "FILE OPERATIONS" << endl;
        cout << "20. Save Grid Configuration" << endl;
        cout << "21. Load Grid Configuration" << endl;
        cout << "22. Export Daily Report to File" << endl;
        cout << "----------------------------------------------------------" << endl;
        cout << "0. Exit Program" << endl;
        cout << "----------------------------------------------------------" << endl;
        cout << "Enter your choice: ";
        cin >> choice;

        // ================= PHASE 1 =================
        if (choice == 1) {
            Generator g;
            cout << "Enter ID: "; cin >> g.id;
            cout << "Enter Name: "; cin.ignore(); cin.getline(g.name, 30);
            cout << "Type (T/H/S/W): "; cin >> g.type;
            cout << "Max Capacity (MW): "; cin >> g.maxCapacity;
            cout << "Fuel Cost ($/MWh): "; cin >> g.fuelCost;
            g.isOnline = true;
            g.minCapacity = 0;
            g.currentOutput = 0;
            // For testing Phase 2, fill the hourly profile with 80% of Max Capacity
            for (int i = 0; i < 24; i++) g.hourlyOutput[i] = g.maxCapacity * 0.8;
            addGenerator(&myGrid, g);
            cout << "Generator added successfully.\n";
        }
        else if (choice == 2) {
            Load l;
            cout << "Enter ID: "; cin >> l.id;
            cout << "Enter Name: "; cin.ignore(); cin.getline(l.name, 30);
            cout << "Priority (1-5): "; cin >> l.priority;
            cout << "Is Critical? (1 = yes, 0 = no): "; cin >> l.isCritical;
            cout << "Base Consumption (MW): "; cin >> l.powerFactor; // reuse input, store base
            double base = l.powerFactor;
            l.isActive = true;
            l.powerFactor = 1.0;

            // Varying hourly consumption profile matching tariff periods:
            // Low demand    (00-06): 40% of base  -- night, very low usage
            // Rising demand (07-09): 70% of base  -- morning ramp up
            // Peak demand   (09-17): 100% of base -- full daytime load
            // Evening       (17-22): 80% of base  -- post-work activity
            // Drop demand   (22-24): 55% of base  -- late night wind down
            for (int i = 0; i < 24; i++) {
                if      (i >= 0  && i < 7)  l.consumption[i] = base * 0.40; // Low demand
                else if (i >= 7  && i < 9)  l.consumption[i] = base * 0.70; // Rising demand
                else if (i >= 9  && i < 17) l.consumption[i] = base * 1.00; // Peak demand
                else if (i >= 17 && i < 22) l.consumption[i] = base * 0.80; // Evening drop
                else                        l.consumption[i] = base * 0.55; // Late night drop
            }
            addLoad(&myGrid, l);
            cout << "Load added successfully.\n";
        }
        else if (choice == 3) {
            int id;
            cout << "Enter Generator ID to remove: "; cin >> id;
            removeGenerator(&myGrid, id);
        }
        else if (choice == 4) {
            int id;
            cout << "Enter Load ID to remove: "; cin >> id;
            removeLoad(&myGrid, id);
        }
        else if (choice == 5) {
            displayGenerators(myGrid);
        }
        else if (choice == 6) {
            displayLoads(myGrid);
        }
        else if (choice == 7) {
            // Set Generator Output Profile -- lets user manually enter hourly output
            int id;
            cout << "Enter Generator ID: "; cin >> id;
            int index = -1;
            for (int i = 0; i < myGrid.numGenerators; i++)
                if (myGrid.generators[i].id == id) { index = i; break; }
            if (index == -1) {
                cout << "Generator not found.\n";
            } else {
                cout << "Generator: " << myGrid.generators[index].name << endl;
                cout << "Choose profile type:\n";
                cout << "  1. Enter all 24 hours manually\n";
                cout << "  2. Set same value for all hours\n";
                cout << "  3. Use automatic day/night profile (80% day, 40% night)\n";
                int pChoice; cin >> pChoice;
                if (pChoice == 1) {
                    cout << "Enter output (MW) for each hour (0-23):\n";
                    for (int h = 0; h < 24; h++) {
                        cout << "  Hour " << h << ": ";
                        cin >> myGrid.generators[index].hourlyOutput[h];
                    }
                } else if (pChoice == 2) {
                    double val;
                    cout << "Enter output value (MW) for all hours: "; cin >> val;
                    for (int h = 0; h < 24; h++) myGrid.generators[index].hourlyOutput[h] = val;
                } else if (pChoice == 3) {
                    double cap = myGrid.generators[index].maxCapacity;
                    for (int h = 0; h < 24; h++) {
                        if (h >= 7 && h < 22) myGrid.generators[index].hourlyOutput[h] = cap * 0.80;
                        else                  myGrid.generators[index].hourlyOutput[h] = cap * 0.40;
                    }
                }
                cout << "Generator profile updated successfully.\n";
            }
        }
        else if (choice == 8) {
            // Set Load Consumption Profile -- lets user manually enter hourly consumption
            int id;
            cout << "Enter Load ID: "; cin >> id;
            int index = -1;
            for (int i = 0; i < myGrid.numLoads; i++)
                if (myGrid.loads[i].id == id) { index = i; break; }
            if (index == -1) {
                cout << "Load not found.\n";
            } else {
                cout << "Load: " << myGrid.loads[index].name << endl;
                cout << "Choose profile type:\n";
                cout << "  1. Enter all 24 hours manually\n";
                cout << "  2. Set same value for all hours\n";
                cout << "  3. Use automatic tariff-based profile (peaks during expensive hours)\n";
                int pChoice; cin >> pChoice;
                if (pChoice == 1) {
                    cout << "Enter consumption (MW) for each hour (0-23):\n";
                    for (int h = 0; h < 24; h++) {
                        cout << "  Hour " << h << ": ";
                        cin >> myGrid.loads[index].consumption[h];
                    }
                } else if (pChoice == 2) {
                    double val;
                    cout << "Enter consumption value (MW) for all hours: "; cin >> val;
                    for (int h = 0; h < 24; h++) myGrid.loads[index].consumption[h] = val;
                } else if (pChoice == 3) {
                    // Find the base (max) consumption from current profile
                    double base = 0;
                    for (int h = 0; h < 24; h++)
                        if (myGrid.loads[index].consumption[h] > base)
                            base = myGrid.loads[index].consumption[h];
                    if (base == 0) { cout << "Enter base consumption (MW): "; cin >> base; }
                    for (int h = 0; h < 24; h++) {
                        if      (h >= 0  && h < 7)  myGrid.loads[index].consumption[h] = base * 0.40;
                        else if (h >= 7  && h < 9)  myGrid.loads[index].consumption[h] = base * 0.70;
                        else if (h >= 9  && h < 17) myGrid.loads[index].consumption[h] = base * 1.00;
                        else if (h >= 17 && h < 22) myGrid.loads[index].consumption[h] = base * 0.80;
                        else                        myGrid.loads[index].consumption[h] = base * 0.55;
                    }
                }
                cout << "Load profile updated successfully.\n";
            }
        }

        // ================= PHASE 2 =================
        else if (choice == 9) {
            // Run Single Hour Simulation -- calculates and displays results for one hour only
            int hour;
            cout << "Enter hour to simulate (0-23): "; cin >> hour;
            myGrid.hourlyGeneration[hour] = calcTotalGeneration(myGrid, hour);
            myGrid.hourlyDemand[hour]     = calcTotalDemand(myGrid, hour);
            myGrid.hourlyBalance[hour]    = calcNetPower(myGrid, hour);
            double loss = myGrid.hourlyGeneration[hour] * myGrid.transmissionLoss;
            cout << "\n=== SINGLE HOUR SIMULATION: Hour " << hour << " ===" << endl;
            cout << "  Generation : " << fixed << setprecision(1) << myGrid.hourlyGeneration[hour] << " MW" << endl;
            cout << "  Demand     : " << fixed << setprecision(1) << myGrid.hourlyDemand[hour]     << " MW" << endl;
            cout << "  Losses     : " << fixed << setprecision(1) << loss                          << " MW" << endl;
            cout << "  Net Balance: " << fixed << setprecision(1) << myGrid.hourlyBalance[hour]    << " MW" << endl;
            cout << "  Tariff     : $" << fixed << setprecision(2) << getTariff(hour)              << "/kWh" << endl;
            cout << "  Status     : " << (myGrid.hourlyBalance[hour] >= 0 ? "OK" : "OVERLOAD - Load shedding needed") << endl;
        }
        else if (choice == 10) {
            run24HourSimulation(&myGrid);
        }
        else if (choice == 11) {
            double required;
            cout << "Enter required power (MW): "; cin >> required;
            dispatchGenerators(&myGrid, required);
        }

        // ================= PHASE 3 =================
        else if (choice == 12) {
            int hour;
            cout << "Enter hour (0-23): ";
            cin >> hour;
            double excess = myGrid.hourlyDemand[hour] - myGrid.hourlyGeneration[hour];
            if (excess > 0)
                shedLoads(&myGrid, excess, hour);
            else
                cout << "No need for load shedding.\n";
        }
        else if (choice == 13) {
            int hour;
            cout << "Enter hour (0-23): ";
            cin >> hour;
            double available = myGrid.hourlyGeneration[hour] - myGrid.hourlyDemand[hour];
            if (available > 0)
                restoreLoad(&myGrid, available, hour);
            else
                cout << "No extra power available.\n";
        }
        else if (choice == 14) {
            cout << "\n=== LOAD PRIORITY LIST ===\n";
            for (int p = 1; p <= 5; p++) {
                for (int i = 0; i < myGrid.numLoads; i++) {
                    if (myGrid.loads[i].priority == p) {
                        cout << "Priority " << p << ": " << myGrid.loads[i].name;
                        if (myGrid.loads[i].isCritical) cout << " (CRITICAL)";
                        cout << endl;
                    }
                }
            }
        }
        else if (choice == 15) {
            double lf = calcLoadFactor(myGrid);
            cout << "Load Factor = " << fixed << setprecision(1) << lf << "%" << endl;
        }
        else if (choice == 24) {
            double df = calcDiversityFactor(myGrid);
            cout << "Diversity Factor = " << fixed << setprecision(2) << df << endl;
        }
        else if (choice == 16) {
            int hour;
            cout << "Enter hour (0-23): ";
            cin >> hour;
            double rm = calcReserveMargin(myGrid, hour);
            cout << "Reserve Margin = " << fixed << setprecision(1) << rm << "%" << endl;
        }
        else if (choice == 17) {
            int hour;
            cout << "Enter hour (0-23): ";
            cin >> hour;
            generateAlerts(myGrid, hour);
        }

        // ================= PHASE 4 =================
        else if (choice == 18) {
            // Show energy cost for each load, total revenue, and generation cost
            double tariff[24];
            for (int h = 0; h < 24; h++) tariff[h] = getTariff(h);

            cout << "\n=== ENERGY COST BREAKDOWN ===" << endl;
            cout << left << setw(25) << "Load Name" << setw(15) << "Cost ($)" << endl;
            cout << "----------------------------------------" << endl;
            for (int i = 0; i < myGrid.numLoads; i++) {
                double cost = calcLoadEnergyCost(myGrid.loads[i], tariff);
                cout << left << setw(25) << myGrid.loads[i].name
                     << "$" << fixed << setprecision(2) << cost << endl;
            }
            cout << "----------------------------------------" << endl;
            cout << "Total Revenue      : $" << fixed << setprecision(2) << calcTotalRevenue(myGrid) << endl;
            cout << "Total Gen Cost     : $" << fixed << setprecision(2) << calcGenerationCost(myGrid) << endl;
            cout << "Estimated Profit   : $" << fixed << setprecision(2)
                 << (calcTotalRevenue(myGrid) - calcGenerationCost(myGrid) - 50000.0) << endl;
        }
        else if (choice == 19) {
            generateDailyReport(myGrid);
        }
        else if (choice == 20) {
            saveGridConfig(myGrid, "grid_config.txt");
        }
        else if (choice == 21) {
            myGrid = loadGridConfig("grid_config.txt");
        }
        else if (choice == 22) {
            exportDailyReport(myGrid, "daily_report.txt");
        }
        else if (choice == 23) {
            cout << "\n=== ALERTS FOR ALL 24 HOURS ===" << endl;
            bool anyAlert = false;
            for (int h = 0; h < 24; h++) {
                if (myGrid.hourlyBalance[h] < 0) {
                    cout << "  [OVERLOAD]    Hour " << setw(2) << h
                         << " | Deficit : " << fixed << setprecision(1)
                         << fabs(myGrid.hourlyBalance[h]) << " MW" << endl;
                    anyAlert = true;
                }
                double rm = calcReserveMargin(myGrid, h);
                if (rm < 15) {
                    cout << "  [LOW RESERVE] Hour " << setw(2) << h
                         << " | Margin  : " << fixed << setprecision(1)
                         << rm << "%" << endl;
                    anyAlert = true;
                }
            }
            if (!anyAlert) cout << "  No alerts. Grid is fully stable." << endl;
        }
    }
    return 0;
}

// ============================================================
//              PHASE 3 IMPLEMENTATIONS
// ============================================================

// ----- Load Shedding -----
// Cuts off electricity when demand > supply, starting from lowest priority
void shedLoads(PowerGrid* grid, double excessDemand, int hour) {
    for (int p = 5; p >= 1; p--) { // Loop through priorities (5=lowest, 1=highest), cut least important first
        for (int i = 0; i < grid->numLoads; i++) { // Check every load
            if (grid->loads[i].isActive == true && grid->loads[i].isCritical == false && grid->loads[i].priority == p) { // Pick loads that are on, not critical, and match priority
                grid->loads[i].isActive = false;                       // Turn it off
                double reduction = grid->loads[i].consumption[hour];   // How much power that load was using
                excessDemand = excessDemand - reduction;               // Reduce the extra demand
                cout << "Shedding Load: " << grid->loads[i].name << endl; // Print which load was turned off
                if (excessDemand <= 0) return; // When problem is solved, stop
            }
        }
    }
}

// ----- Load Restoration -----
// Turns loads back on when surplus power is available, highest priority first
void restoreLoad(PowerGrid* grid, double availablePower, int hour) {
    for (int p = 1; p <= 5; p++) { // Loop priorities (restore most important first)
        for (int i = 0; i < grid->numLoads; i++) { // Check every load
            if (grid->loads[i].isActive == false && grid->loads[i].isCritical == false) { // Only look at off loads
                double needed = grid->loads[i].consumption[hour]; // Amount of power needed
                if (availablePower >= needed) {           // Check if enough power available
                    grid->loads[i].isActive = true;       // Then turn it on
                    availablePower = availablePower - needed; // Reduce available power
                    cout << "Restored Load: " << grid->loads[i].name << endl; // Print which one was restored
                }
            }
        }
    }
}

// ----- Load Factor -----
// Calculates efficiency: Average Load / Peak Load * 100%
double calcLoadFactor(PowerGrid grid) {
    double total = 0; // Sum of all demand
    double peak = 0;  // Highest demand
    for (int i = 0; i < 24; i++) {         // Loop through 24 hours
        total = total + grid.hourlyDemand[i]; // Add each hour's demand
        if (grid.hourlyDemand[i] > peak) {    // Check if this hour is highest
            peak = grid.hourlyDemand[i];       // Then update peak
        }
    }
    if (peak == 0) return 0;         // Avoid dividing by 0
    double average = total / 24;     // Find average demand
    return (average / peak) * 100;   // Return percentage efficiency
}

// ----- Reserve Margin -----
// Checks how much extra generation capacity we have above current demand
double calcReserveMargin(PowerGrid grid, int hour) {
    double totalCapacity = 0; // Store total power available
    for (int i = 0; i < grid.numGenerators; i++) {               // Loop through generators
        totalCapacity = totalCapacity + grid.generators[i].maxCapacity; // Add each generator capacity
    }
    double demand = grid.hourlyDemand[hour]; // Demand for that hour
    if (demand == 0) return 0;               // Avoid dividing by 0
    return ((totalCapacity - demand) / demand) * 100; // Reserve percentage
}

// ----- Alert System -----
// Shows warnings if overload or low reserve detected
void generateAlerts(PowerGrid grid, int hour) {
    if (grid.hourlyBalance[hour] < 0) { // If supply < demand
        cout << "ALERT: OVERLOAD at hour " << hour << endl;
    }
    double rm = calcReserveMargin(grid, hour); // Calculate reserve margin
    if (rm < 15) {                             // If reserve is too low
        cout << "ALERT: LOW RESERVE at hour " << hour << endl;
    }
    if (grid.hourlyBalance[hour] >= 0 && calcReserveMargin(grid, hour) >= 15) {
        cout << "No alerts for hour " << hour << ". Grid is stable." << endl;
    }
}

// ----- Generator Dispatch (Merit Order) -----
// Dispatches generators in order of cheapest fuel cost first (merit order)
// until required power demand is met, respecting min/max capacity limits
void dispatchGenerators(PowerGrid* grid, double requiredPower) {
    // Step 1: Turn all generators offline to start fresh dispatch
    for (int i = 0; i < grid->numGenerators; i++)
        grid->generators[i].isOnline = false;

    // Step 2: Simple bubble sort by fuel cost (cheapest first = merit order)
    for (int i = 0; i < grid->numGenerators - 1; i++) {
        for (int j = 0; j < grid->numGenerators - i - 1; j++) {
            if (grid->generators[j].fuelCost > grid->generators[j + 1].fuelCost) {
                Generator temp = grid->generators[j];
                grid->generators[j] = grid->generators[j + 1];
                grid->generators[j + 1] = temp;
            }
        }
    }

    // Step 3: Dispatch generators one by one until demand is met
    double dispatched = 0;
    cout << "\n=== GENERATOR DISPATCH (MERIT ORDER) ===" << endl;
    for (int i = 0; i < grid->numGenerators; i++) {
        if (dispatched >= requiredPower) break; // Stop when demand is met

        grid->generators[i].isOnline = true; // Turn generator on
        double output = grid->generators[i].maxCapacity * 0.8; // Run at 80% capacity
        dispatched += output;

        cout << "Dispatched: " << grid->generators[i].name
             << " | Cost: $" << grid->generators[i].fuelCost << "/MWh"
             << " | Output: " << fixed << setprecision(1) << output << " MW" << endl;
    }
    cout << "Total Dispatched: " << fixed << setprecision(1) << dispatched << " MW"
         << " | Required: " << requiredPower << " MW" << endl;
    if (dispatched >= requiredPower)
        cout << "Demand successfully met." << endl;
    else
        cout << "WARNING: Insufficient generation. Deficit: "
             << fixed << setprecision(1) << (requiredPower - dispatched) << " MW" << endl;
    cout << "========================================\n" << endl;
}

// ----- Diversity Factor -----
// Calculates how spread out individual load peaks are vs the system peak
// Formula: Sum of individual peaks / System coincident peak
// Always >= 1. Higher value = more diverse load profiles (better for the grid)
double calcDiversityFactor(PowerGrid grid) {
    double sumIndividualPeaks = 0; // Sum of each load's personal highest hour

    for (int i = 0; i < grid.numLoads; i++) { // Loop through every load
        double peakLoad = 0;
        for (int h = 0; h < 24; h++) { // Find this load's peak hour
            if (grid.loads[i].consumption[h] > peakLoad)
                peakLoad = grid.loads[i].consumption[h];
        }
        sumIndividualPeaks += peakLoad; // Add it to the total
    }

    double systemPeak = findPeakDemand(grid); // The actual highest total system demand hour
    if (systemPeak == 0) return 0;            // Avoid divide by zero

    return sumIndividualPeaks / systemPeak;   // Diversity Factor (always >= 1)
}

// ============================================================
//              PHASE 4 IMPLEMENTATIONS
// ============================================================

// ----- Tariff Structure -----
// Returns the time-of-use electricity tariff ($/kWh) for a given hour
// Low demand    (00-06): $3.95  | Rising demand (07-09): $5.98
// Peak demand   (09-17): $9.50  | Evening       (17-22): $5.98
// Drop demand   (22-24): $6.00
double getTariff(int hour) {
    if (hour >= 0  && hour < 7)  return 3.95; // Low demand:    midnight to 7am
    if (hour >= 7  && hour < 9)  return 5.98; // Rising demand: 7am to 9am
    if (hour >= 9  && hour < 17) return 9.50; // Peak demand:   9am to 5pm
    if (hour >= 17 && hour < 22) return 5.98; // Evening:       5pm to 10pm
    return 6.00;                               // Drop demand:   10pm to midnight
}

// ----- Load Energy Cost -----
// Calculates the total energy cost for a single load over 24 hours
// Formula: Cost = sum of (consumption[h] * tariff[h] * 1000) -- MW to kW conversion
double calcLoadEnergyCost(Load load, double tariff[]) {
    double cost = 0;
    for (int h = 0; h < 24; h++) {
        cost += load.consumption[h] * tariff[h] * 1000; // MW * $/kWh * 1000 kW/MW = $
    }
    return cost;
}

// ----- Total Revenue -----
// Only counts revenue from power actually served (generation side)
// If generation < demand, revenue is scaled down proportionally per hour
double calcTotalRevenue(PowerGrid grid) {
    double tariff[24];
    for (int h = 0; h < 24; h++) tariff[h] = getTariff(h);

    double revenue = 0;
    for (int h = 0; h < 24; h++) {
        double gen    = grid.hourlyGeneration[h];
        double demand = grid.hourlyDemand[h];
        // Power actually delivered = whichever is smaller: generation or demand
        double served = (gen < demand) ? gen : demand;
        revenue += served * tariff[h] * 1000; // MW * $/kWh * 1000 = $
    }
    return revenue;
}

// ----- Generation Cost -----
// Calculates total fuel cost across all generators for all 24 hours
// Formula: Cost = sum of (hourlyOutput[h] * fuelCost) for all generators and hours
double calcGenerationCost(PowerGrid grid) {
    double cost = 0;
    for (int i = 0; i < grid.numGenerators; i++) {
        for (int h = 0; h < 24; h++) {
            cost += grid.generators[i].hourlyOutput[h] * grid.generators[i].fuelCost;
        }
    }
    return cost;
}

// ----- Statistics Functions -----

// Returns the highest hourly demand value across the 24-hour period
double findPeakDemand(PowerGrid grid) {
    double peak = 0;
    for (int h = 0; h < 24; h++) {
        if (grid.hourlyDemand[h] > peak)
            peak = grid.hourlyDemand[h];
    }
    return peak;
}

// Returns the lowest hourly demand value across the 24-hour period
double findMinDemand(PowerGrid grid) {
    double minD = grid.hourlyDemand[0];
    for (int h = 1; h < 24; h++) {
        if (grid.hourlyDemand[h] < minD)
            minD = grid.hourlyDemand[h];
    }
    return minD;
}

// Calculates average demand across all 24 hours
double calcAverageDemand(PowerGrid grid) {
    double total = 0;
    for (int h = 0; h < 24; h++) total += grid.hourlyDemand[h];
    return total / 24;
}

// Returns the hour (0-23) at which demand is highest
int findPeakHour(PowerGrid grid) {
    int peakHour = 0;
    double peak = grid.hourlyDemand[0];
    for (int h = 1; h < 24; h++) {
        if (grid.hourlyDemand[h] > peak) {
            peak = grid.hourlyDemand[h];
            peakHour = h;
        }
    }
    return peakHour;
}

// Calculates total energy generated over 24 hours (MWh)
// Since each interval = 1 hour, Energy (MWh) = sum of hourly generation (MW * 1h)
double calcTotalEnergy(PowerGrid grid) {
    double total = 0;
    for (int h = 0; h < 24; h++) total += grid.hourlyGeneration[h];
    return total; // MWh
}

// ----- Daily Report (Console) -----
// Generates and displays the full comprehensive daily report
void generateDailyReport(PowerGrid grid) {

    // Pre-calculate all needed values
    double tariff[24];
    for (int h = 0; h < 24; h++) tariff[h] = getTariff(h);

    double totalGeneration   = calcTotalEnergy(grid);
    double totalDemandServed = 0;
    for (int h = 0; h < 24; h++) totalDemandServed += grid.hourlyDemand[h];

    double totalLosses   = totalGeneration * grid.transmissionLoss;
    double peakDemand    = findPeakDemand(grid);
    double minDemand     = findMinDemand(grid);
    double avgDemand     = calcAverageDemand(grid);
    int    peakHour      = findPeakHour(grid);
    double revenue       = calcTotalRevenue(grid);
    double genCost       = calcGenerationCost(grid);
    double operatingCost = 50000.0; // Fixed operating cost assumption
    double profit        = revenue - genCost - operatingCost;

    // Load factor
    double lf = (peakDemand > 0) ? (avgDemand / peakDemand) * 100 : 0;

    // Reserve margin at peak demand
    double totalCapacity = 0;
    for (int i = 0; i < grid.numGenerators; i++) totalCapacity += grid.generators[i].maxCapacity;
    double rm = (peakDemand > 0) ? ((totalCapacity - peakDemand) / peakDemand) * 100 : 0;

    // Count load shedding hours (balance < 0)
    int shedHours = 0;
    for (int h = 0; h < 24; h++) {
        if (grid.hourlyBalance[h] < 0) shedHours++;
    }
    double lolp = ((double)shedHours / 24) * 100;

    // Breakdown by tariff period using new rates
    double lowEnergy=0, risingEnergy=0, peakEnergy=0, eveningEnergy=0, dropEnergy=0;
    double lowRev=0,    risingRev=0,    peakRev=0,    eveningRev=0,    dropRev=0;
    for (int h = 0; h < 24; h++) {
        double served = (grid.hourlyGeneration[h] < grid.hourlyDemand[h])
                        ? grid.hourlyGeneration[h] : grid.hourlyDemand[h];
        double rev = served * tariff[h] * 1000;
        if      (h >= 0  && h < 7)  { lowEnergy     += served; lowRev     += rev; }
        else if (h >= 7  && h < 9)  { risingEnergy  += served; risingRev  += rev; }
        else if (h >= 9  && h < 17) { peakEnergy    += served; peakRev    += rev; }
        else if (h >= 17 && h < 22) { eveningEnergy += served; eveningRev += rev; }
        else                        { dropEnergy    += served; dropRev    += rev; }
    }

    // Default breakdown generation cost by generator type - it can be changed with option 7
    double thermalCost = 0, hydroCost = 0;
    double thermalMWh  = 0, hydroMWh  = 0, solarMWh = 0, windMWh = 0;
    for (int i = 0; i < grid.numGenerators; i++) {
        double genMWh = 0;
        for (int h = 0; h < 24; h++) genMWh += grid.generators[i].hourlyOutput[h];
        double cost = genMWh * grid.generators[i].fuelCost;

        if      (grid.generators[i].type == 'T') { thermalCost += cost; thermalMWh += genMWh; }
        else if (grid.generators[i].type == 'H') { hydroCost   += cost; hydroMWh   += genMWh; }
        else if (grid.generators[i].type == 'S') { solarMWh    += genMWh; }
        else if (grid.generators[i].type == 'W') { windMWh     += genMWh; }
    }

    // Average cost of electricity
    double ace = (totalGeneration > 0) ? (genCost / totalGeneration) : 0;

    // Print report to console
    cout << "\n======================================================" << endl;
    cout << "                  DAILY ECONOMIC REPORT        " << endl;
    cout << "======================================================" << endl;

    cout << "\nENERGY SUMMARY:" << endl;
    cout << "  Total Generation    : " << fixed << setprecision(1) << totalGeneration   << " MWh" << endl;
    cout << "  Total Demand Served : " << fixed << setprecision(1) << totalDemandServed << " MWh" << endl;
    cout << "  Transmission Losses : " << fixed << setprecision(1) << totalLosses
         << " MWh (" << fixed << setprecision(1) << grid.transmissionLoss * 100 << "%)" << endl;

    cout << "\nDEMAND STATISTICS:" << endl;
    cout << "  Peak Demand    : " << fixed << setprecision(1) << peakDemand << " MW (Hour " << peakHour << ")" << endl;
    cout << "  Minimum Demand : " << fixed << setprecision(1) << minDemand  << " MW" << endl;
    cout << "  Average Demand : " << fixed << setprecision(1) << avgDemand  << " MW" << endl;

    cout << "\nGENERATION COSTS BY TYPE:" << endl;
    if (thermalMWh > 0)
        cout << "  Thermal Generation : $" << fixed << setprecision(0) << thermalCost
             << " (" << fixed << setprecision(1) << thermalMWh << " MWh)" << endl;
    if (hydroMWh > 0)
        cout << "  Hydro Generation   : $" << fixed << setprecision(0) << hydroCost
             << " (" << fixed << setprecision(1) << hydroMWh << " MWh)" << endl;
    if (solarMWh > 0)
        cout << "  Solar Generation   : $0 (" << fixed << setprecision(1) << solarMWh << " MWh, free)" << endl;
    if (windMWh > 0)
        cout << "  Wind Generation    : $0 (" << fixed << setprecision(1) << windMWh << " MWh, free)" << endl;
    cout << "  ----------------------------------------" << endl;
    cout << "  Total Generation Cost     : $" << fixed << setprecision(0) << genCost << endl;
    cout << "  Avg Cost of Electricity   : $" << fixed << setprecision(2) << ace << "/MWh" << endl;

    cout << "\nREVENUE BY TARIFF PERIOD:" << endl;
    cout << "  Low Demand    (00-07) @ $3.95/kWh : $" << fixed << setprecision(0) << lowRev
         << " (" << fixed << setprecision(1) << lowEnergy << " MWh)" << endl;
    cout << "  Rising Demand (07-09) @ $5.98/kWh : $" << fixed << setprecision(0) << risingRev
         << " (" << fixed << setprecision(1) << risingEnergy << " MWh)" << endl;
    cout << "  Peak Demand   (09-17) @ $9.50/kWh : $" << fixed << setprecision(0) << peakRev
         << " (" << fixed << setprecision(1) << peakEnergy << " MWh)" << endl;
    cout << "  Evening       (17-22) @ $6.50/kWh : $" << fixed << setprecision(0) << eveningRev
         << " (" << fixed << setprecision(1) << eveningEnergy << " MWh)" << endl;
    cout << "  Drop Demand   (22-24) @ $6.00/kWh : $" << fixed << setprecision(0) << dropRev
         << " (" << fixed << setprecision(1) << dropEnergy << " MWh)" << endl;
    cout << "  ----------------------------------------" << endl;
    cout << "  Total Revenue : $" << fixed << setprecision(0) << revenue << endl;

    cout << "\nPROFITABILITY:" << endl;
    cout << "  Revenue          :  $" << fixed << setprecision(0) <<  revenue << endl;
    cout << "  Generation Cost  : -$" << fixed << setprecision(0) << genCost << endl;
    cout << "  Operating Cost   : -$" << fixed << setprecision(0) << operatingCost << endl;
    cout << "  ----------------------------------------" << endl;
    cout << "  Net Profit       :  $" << fixed << setprecision(0) << profit << endl;

    cout << "\nRELIABILITY METRICS:" << endl;
    cout << "  Load Factor        : " << fixed << setprecision(1) << lf << "%" << endl;
    cout << "  Reserve Margin     : " << fixed << setprecision(1) << rm << "%" << endl;
    cout << "  Loss of Load Hours : " << shedHours << " (" << fixed << setprecision(1) << lolp << "%)" << endl;
    if (rm < 15) cout << "  ** WARNING: Reserve Margin below 15% minimum! **" << endl;

    cout << "\nALERTS SUMMARY:" << endl;
    bool anyAlert = false;
    for (int h = 0; h < 24; h++) {
        if (grid.hourlyBalance[h] < 0) {
            cout << "  [OVERLOAD] Hour " << setw(2) << h
                 << " | Deficit: " << fixed << setprecision(1) << fabs(grid.hourlyBalance[h]) << " MW" << endl;
            anyAlert = true;
        }
    }
    if (!anyAlert) cout << "  No alerts recorded. Grid operated stably." << endl;

    cout << "======================================================\n" << endl;
}

// ----- Save Grid Configuration -----
// Writes all generator and load data to a neatly formatted text file
void saveGridConfig(PowerGrid grid, const char* filename) {
    ofstream file(filename);
    if (!file) {
        cout << "Error: Could not open file for saving.\n";
        return;
    }

    file << "GRID_CONFIG_V1\n";
    file << "TRANSMISSION_LOSS " << grid.transmissionLoss << "\n";
    file << "NUM_GENERATORS " << grid.numGenerators << "\n\n";

    for (int i = 0; i < grid.numGenerators; i++) {
        Generator& g = grid.generators[i];
        file << "GEN " << g.id << " " << g.type << " " << g.maxCapacity << " "
             << g.minCapacity << " " << g.fuelCost << " " << g.isOnline << " "
             << g.name << "\n";
        // Write hourly output 8 values per line for readability
        for (int h = 0; h < 24; h++) {
            file << fixed << setprecision(1) << g.hourlyOutput[h];
            if (h < 23) file << " ";
            if ((h + 1) % 8 == 0) file << "\n"; // new line every 8 values
        }
        file << "\n";
    }

    file << "\nNUM_LOADS " << grid.numLoads << "\n\n";
    for (int i = 0; i < grid.numLoads; i++) {
        Load& l = grid.loads[i];
        file << "LOAD " << l.id << " " << l.priority << " " << l.isCritical
             << " " << l.isActive << " " << l.powerFactor << " "
             << l.name << "\n";
        // Write hourly consumption 8 values per line for readability
        for (int h = 0; h < 24; h++) {
            file << fixed << setprecision(1) << l.consumption[h];
            if (h < 23) file << " ";
            if ((h + 1) % 8 == 0) file << "\n"; // new line every 8 values
        }
        file << "\n";
    }

    file.close();
    cout << "Grid configuration saved to " << filename << endl;
}

// ----- Load Grid Configuration -----
// Reads a grid configuration from a file previously saved by saveGridConfig()
PowerGrid loadGridConfig(const char* filename) {
    PowerGrid grid;
    initializeGrid(&grid);

    ifstream file(filename);
    if (!file) {
        cout << "Error: Could not open file for loading.\n";
        return grid;
    }

    char header[30];
    file >> header; // "GRID_CONFIG_V1"

    char label[30];
    file >> label >> grid.transmissionLoss; // TRANSMISSION_LOSS value

    int numGen;
    file >> label >> numGen; // NUM_GENERATORS value
    for (int i = 0; i < numGen; i++) {
        Generator g;
        file >> label >> g.id >> g.type >> g.maxCapacity >> g.minCapacity
             >> g.fuelCost >> g.isOnline;
        file.ignore(); // skip space before name
        file.getline(g.name, 30);
        for (int h = 0; h < 24; h++) file >> g.hourlyOutput[h];
        g.currentOutput = 0;
        addGenerator(&grid, g);
    }

    int numLoads;
    file >> label >> numLoads; // NUM_LOADS value
    for (int i = 0; i < numLoads; i++) {
        Load l;
        file >> label >> l.id >> l.priority >> l.isCritical >> l.isActive >> l.powerFactor;
        file.ignore();
        file.getline(l.name, 30);
        for (int h = 0; h < 24; h++) file >> l.consumption[h];
        addLoad(&grid, l);
    }

    file.close();
    cout << "Grid configuration loaded from " << filename << endl;
    return grid;
}

// ----- Export Daily Report to File -----
// Saves the full daily report to a text file
// Automatically recalculates simulation data if hourly arrays are empty
void exportDailyReport(PowerGrid grid, const char* filename) {
    ofstream file(filename);
    if (!file) {
        cout << "Error: Could not open file for export.\n";
        return;
    }

    // Check if simulation has been run -- if all generation is 0, recalculate now
    bool simDone = false;
    for (int h = 0; h < 24; h++) {
        if (grid.hourlyGeneration[h] > 0) { simDone = true; break; }
    }
    if (!simDone) {
        cout << "Note: Simulation not yet run. Calculating now for export...\n";
        for (int h = 0; h < 24; h++) {
            // Sum online generator outputs for this hour
            double gen = 0;
            for (int i = 0; i < grid.numGenerators; i++)
                if (grid.generators[i].isOnline) gen += grid.generators[i].hourlyOutput[h];
            // Sum active load consumptions for this hour
            double dem = 0;
            for (int i = 0; i < grid.numLoads; i++)
                if (grid.loads[i].isActive) dem += grid.loads[i].consumption[h];
            double losses = gen * grid.transmissionLoss;
            grid.hourlyGeneration[h] = gen;
            grid.hourlyDemand[h]     = dem;
            grid.hourlyBalance[h]    = gen - dem - losses;
        }
    }

    double tariff[24];
    for (int h = 0; h < 24; h++) tariff[h] = getTariff(h);

    double totalGen      = calcTotalEnergy(grid);
    double totalDemand   = 0;
    for (int h = 0; h < 24; h++) totalDemand += grid.hourlyDemand[h];
    double totalLosses   = totalGen * grid.transmissionLoss;
    double revenue       = calcTotalRevenue(grid);
    double genCost       = calcGenerationCost(grid);
    double operatingCost = 50000.0;
    double profit        = revenue - genCost - operatingCost;
    double peakD         = findPeakDemand(grid);
    double minD          = findMinDemand(grid);
    double avgD          = calcAverageDemand(grid);
    int    peakH         = findPeakHour(grid);
    double lf            = (peakD > 0) ? (avgD / peakD) * 100 : 0;
    double ace           = (totalGen > 0) ? (genCost / totalGen) : 0;

    double totalCapacity = 0;
    for (int i = 0; i < grid.numGenerators; i++) totalCapacity += grid.generators[i].maxCapacity;
    double rm = (peakD > 0) ? ((totalCapacity - peakD) / peakD) * 100 : 0;

    int shedHours = 0;
    for (int h = 0; h < 24; h++) if (grid.hourlyBalance[h] < 0) shedHours++;
    double lolp = ((double)shedHours / 24) * 100;

    // Tariff period breakdown
    double lowE=0, risE=0, pkE=0, eveE=0, drpE=0;
    double lowR=0, risR=0, pkR=0, eveR=0, drpR=0;
    for (int h = 0; h < 24; h++) {
        double served = (grid.hourlyGeneration[h] < grid.hourlyDemand[h])
                        ? grid.hourlyGeneration[h] : grid.hourlyDemand[h];
        double rev = served * tariff[h] * 1000;
        if      (h >= 0  && h < 7)  { lowE += served; lowR += rev; }
        else if (h >= 7  && h < 9)  { risE += served; risR += rev; }
        else if (h >= 9  && h < 17) { pkE  += served; pkR  += rev; }
        else if (h >= 17 && h < 22) { eveE += served; eveR += rev; }
        else                        { drpE += served; drpR += rev; }
    }

    // Generation cost breakdown by type
    double thermalCost=0, hydroCost=0;
    double thermalMWh=0,  hydroMWh=0, solarMWh=0, windMWh=0;
    for (int i = 0; i < grid.numGenerators; i++) {
        double genMWh = 0;
        for (int h = 0; h < 24; h++) genMWh += grid.generators[i].hourlyOutput[h];
        double cost = genMWh * grid.generators[i].fuelCost;
        if      (grid.generators[i].type == 'T') { thermalCost += cost; thermalMWh += genMWh; }
        else if (grid.generators[i].type == 'H') { hydroCost   += cost; hydroMWh   += genMWh; }
        else if (grid.generators[i].type == 'S') { solarMWh    += genMWh; }
        else if (grid.generators[i].type == 'W') { windMWh     += genMWh; }
    }

    file << "======================================================\n";
    file << "               DAILY ECONOMIC REPORT        \n";
    file << "======================================================\n\n";

    file << "ENERGY SUMMARY:\n";
    file << "  Total Generation    : " << fixed << setprecision(1) << totalGen    << " MWh\n";
    file << "  Total Demand Served : " << fixed << setprecision(1) << totalDemand << " MWh\n";
    file << "  Transmission Losses : " << fixed << setprecision(1) << totalLosses
         << " MWh (" << fixed << setprecision(1) << grid.transmissionLoss * 100 << "%)\n";

    file << "\nDEMAND STATISTICS:\n";
    file << "  Peak Demand    : " << fixed << setprecision(1) << peakD << " MW (Hour " << peakH << ")\n";
    file << "  Minimum Demand : " << fixed << setprecision(1) << minD  << " MW\n";
    file << "  Average Demand : " << fixed << setprecision(1) << avgD  << " MW\n";

    file << "\nGENERATION COSTS BY TYPE:\n";
    if (thermalMWh > 0)
        file << "  Thermal : $" << fixed << setprecision(0) << thermalCost
             << " (" << fixed << setprecision(1) << thermalMWh << " MWh)\n";
    if (hydroMWh > 0)
        file << "  Hydro   : $" << fixed << setprecision(0) << hydroCost
             << " (" << fixed << setprecision(1) << hydroMWh << " MWh)\n";
    if (solarMWh > 0)
        file << "  Solar   : $0 (" << fixed << setprecision(1) << solarMWh << " MWh, free)\n";
    if (windMWh > 0)
        file << "  Wind    : $0 (" << fixed << setprecision(1) << windMWh << " MWh, free)\n";
    file << "  Total Generation Cost : $" << fixed << setprecision(0) << genCost << "\n";

    file << "\nREVENUE BY TARIFF PERIOD:\n";
    file << "  Low Demand    (00-07) @ $3.95/kWh : $" << fixed << setprecision(0) << lowR
         << " (" << fixed << setprecision(1) << lowE << " MWh)\n";
    file << "  Rising Demand (07-09) @ $5.98/kWh : $" << fixed << setprecision(0) << risR
         << " (" << fixed << setprecision(1) << risE << " MWh)\n";
    file << "  Peak Demand   (09-17) @ $9.50/kWh : $" << fixed << setprecision(0) << pkR
         << " (" << fixed << setprecision(1) << pkE << " MWh)\n";
    file << "  Evening       (17-22) @ $6.50/kWh : $" << fixed << setprecision(0) << eveR
         << " (" << fixed << setprecision(1) << eveE << " MWh)\n";
    file << "  Drop Demand   (22-24) @ $6.00/kWh : $" << fixed << setprecision(0) << drpR
         << " (" << fixed << setprecision(1) << drpE << " MWh)\n";
    file << "  Total Revenue : $" << fixed << setprecision(0) << revenue << "\n";

    file << "\nPROFITABILITY:\n";
    file << "  Revenue          :  $" << fixed << setprecision(0) << revenue       << "\n";
    file << "  Generation Cost  : -$" << fixed << setprecision(0) << genCost       << "\n";
    file << "  Operating Cost   : -$" << fixed << setprecision(0) << operatingCost << "\n";
    file << "  Net Profit       :  $" << fixed << setprecision(0) << profit        << "\n";
    file << "  Avg Cost/Elec    :  $" << fixed << setprecision(2) << ace           << "/MWh\n";

    file << "\nRELIABILITY METRICS:\n";
    file << "  Load Factor        : " << fixed << setprecision(1) << lf       << "%\n";
    file << "  Reserve Margin     : " << fixed << setprecision(1) << rm       << "%\n";
    file << "  Loss of Load Hours : " << shedHours << " ("
         << fixed << setprecision(1) << lolp << "%)\n";
    if (rm < 15) file << "  ** WARNING: Reserve Margin below 15% minimum! **\n";

    file << "\nHOURLY DETAIL:\n";
    file << left
         << setw(6)  << "Hour"
         << setw(12) << "Gen(MW)"
         << setw(12) << "Demand(MW)"
         << setw(12) << "Loss(MW)"
         << setw(12) << "Balance(MW)"
         << setw(14) << "Tariff($/kWh)"
         << "Status\n";
    file << "------------------------------------------------------------------------\n";
    for (int h = 0; h < 24; h++) {
        double loss = grid.hourlyGeneration[h] * grid.transmissionLoss;
        // Format hour as 2-digit
        char hStr[4]; //declares a small character array to hold the hour as text
        if (h < 10) { hStr[0]='0'; hStr[1]=('0'+h); hStr[2]='\0'; } // when hour is less than 10 --> put '0' then number (example: 0 --> 03) 
        else        { hStr[0]=('0'+h/10); hStr[1]=('0'+h%10); hStr[2]='\0'; } // when hour is greater than 10 --> put '1' then number (example: 4 --> 14)
        file << left
             << setw(6)  << hStr
             << setw(12) << fixed << setprecision(1) << grid.hourlyGeneration[h]
             << setw(12) << grid.hourlyDemand[h]
             << setw(12) << loss
             << setw(12) << grid.hourlyBalance[h]
             << setw(14) << getTariff(h)
             << (grid.hourlyBalance[h] >= 0 ? "OK" : "SHED") << "\n";
    }
    file << "------------------------------------------------------------------------\n";

    file << "\nALERTS:\n";
    bool anyAlert = false;
    for (int h = 0; h < 24; h++) {
        if (grid.hourlyBalance[h] < 0) {
            file << "  [OVERLOAD] Hour " << h << " | Deficit: "
                 << fixed << setprecision(1) << fabs(grid.hourlyBalance[h]) << " MW\n";
            anyAlert = true;
        }
    }
    if (!anyAlert) file << "  No alerts. Grid operated stably.\n";

    file << "======================================================\n";
    file.close();
    cout << "Daily report exported to " << filename << endl;
}