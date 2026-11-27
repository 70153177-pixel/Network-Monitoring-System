#include <iostream>
#include <string>
#include <vector>
#include <ctime>
#include <cstdlib>
#include <thread>
#include <chrono>
using namespace std;

// Class for managing server information
class Server
{
private:
    int serverID;
    string serverName;
    bool status;

    // Self-healing statistics
    int faultsDetected;
    int healedCount;
    int escalatedCount;

public:

    // Constructor
    Server(int id, string name, bool s)
    {
        serverID = id;
        serverName = name;
        status = s;
        faultsDetected = 0;
        healedCount = 0;
        escalatedCount = 0;
    }

    // Change server status
    void changeStatus(bool s)
    {
        status = s;
    }

    // Check if server is online
    bool isOnline()
    {
        return status;
    }

    string getName()
    {
        return serverName;
    }

    int getID()
    {
        return serverID;
    }

    void recordDetected()  { faultsDetected++; }
    void recordHealed()    { healedCount++; }
    void recordEscalated() { escalatedCount++; }

    int getDetected()  { return faultsDetected; }
    int getHealed()    { return healedCount; }
    int getEscalated() { return escalatedCount; }

    // Display server details
    void displayStatus()
    {
        cout << "Server ID: " << serverID << endl;
        cout << "Server Name: " << serverName << endl;

        if(status)
            cout << "Status: ONLINE" << endl;
        else
            cout << "Status: OFFLINE" << endl;
    }
};

// Records every self-healing event with a timestamp
class HealingLogger
{
private:
    vector<string> entries;

public:
    void add(const string &msg)
    {
        time_t now = time(0);
        char buf[16];
        strftime(buf, sizeof(buf), "%H:%M:%S", localtime(&now));
        entries.push_back(string("[") + buf + "] " + msg);
    }

    void show()
    {
        cout << "\n===== SELF-HEALING EVENT LOG =====" << endl;

        if(entries.empty())
        {
            cout << "No healing events recorded yet." << endl;
            return;
        }

        for(size_t i = 0; i < entries.size(); i++)
            cout << entries[i] << endl;

        cout << "Total events: " << entries.size() << endl;
    }
};

void pauseMs(int ms)
{
    this_thread::sleep_for(chrono::milliseconds(ms));
}

// Failover: the first online server becomes the active server
void showActiveServer(Server* servers[], int n)
{
    for(int i = 0; i < n; i++)
    {
        if(servers[i]->isOnline())
        {
            cout << "Active Server (failover): " << servers[i]->getName() << endl;
            return;
        }
    }
    cout << "ALERT: No server is available!" << endl;
}

// Tries to recover one failed server (max 3 restart attempts)
bool healServer(Server &s, HealingLogger &logger)
{
    const int MAX_ATTEMPTS = 3;

    s.recordDetected();
    logger.add("FAULT DETECTED: " + s.getName() + " is OFFLINE");

    for(int attempt = 1; attempt <= MAX_ATTEMPTS; attempt++)
    {
        cout << "  Attempt " << attempt << "/" << MAX_ATTEMPTS
             << ": restarting " << s.getName() << "..." << endl;
        pauseMs(400);

        // Each restart attempt has a 70% chance to succeed
        if(rand() % 100 < 70)
        {
            s.changeStatus(true);
            s.recordHealed();
            cout << "  -> " << s.getName() << " recovered successfully." << endl;
            logger.add("HEALED: " + s.getName() + " restarted on attempt " + to_string(attempt));
            return true;
        }

        cout << "  -> restart failed." << endl;
        logger.add("RETRY FAILED: " + s.getName() + " attempt " + to_string(attempt));
    }

    s.recordEscalated();
    cout << "  -> ESCALATED: " << s.getName() << " needs manual intervention!" << endl;
    logger.add("ESCALATED: " + s.getName() + " needs manual intervention");
    return false;
}

// Option 11: scan all servers and heal every failed one
void runSelfHealing(Server* servers[], int n, HealingLogger &logger)
{
    cout << "\n===== SELF-HEALING: AUTO-RECOVERY =====" << endl;
    cout << "Scanning all servers..." << endl;

    int faults = 0;
    int healed = 0;

    for(int i = 0; i < n; i++)
    {
        if(servers[i]->isOnline())
        {
            cout << "[OK] " << servers[i]->getName() << " is healthy." << endl;
        }
        else
        {
            faults++;
            cout << "[FAULT] " << servers[i]->getName()
                 << " is OFFLINE. Starting recovery..." << endl;

            if(healServer(*servers[i], logger))
                healed++;
        }
    }

    if(faults == 0)
    {
        cout << "\nNo faults found. System is healthy." << endl;
        logger.add("SCAN: no faults detected");
    }
    else
    {
        cout << "\nSummary: " << faults << " fault(s) detected, "
             << healed << " healed, "
             << (faults - healed) << " need manual intervention." << endl;
    }

    showActiveServer(servers, n);
}

// Option 12: repeated monitoring cycles with simulated random faults
void continuousMonitor(Server* servers[], int n, HealingLogger &logger)
{
    int cycles;

    cout << "\n===== CONTINUOUS SELF-HEALING MONITOR =====" << endl;
    cout << "Enter number of monitoring cycles (1-10): ";
    cin >> cycles;

    if(cycles < 1 || cycles > 10)
    {
        cout << "Invalid number of cycles!" << endl;
        return;
    }

    for(int c = 1; c <= cycles; c++)
    {
        cout << "\n--- Monitoring Cycle " << c << " ---" << endl;

        // Simulate a random failure
        int victim = rand() % n;
        if(servers[victim]->isOnline() && rand() % 100 < 50)
        {
            servers[victim]->changeStatus(false);
            cout << "[SIMULATED FAULT] " << servers[victim]->getName()
                 << " went OFFLINE." << endl;
            logger.add("SIMULATED FAULT: " + servers[victim]->getName() + " went OFFLINE");
        }

        // Detect and heal
        bool anyFault = false;
        for(int i = 0; i < n; i++)
        {
            if(!servers[i]->isOnline())
            {
                anyFault = true;
                cout << "[FAULT] " << servers[i]->getName()
                     << " is OFFLINE. Self-healing started..." << endl;
                healServer(*servers[i], logger);
            }
        }

        if(!anyFault)
            cout << "All servers healthy. No action needed." << endl;

        pauseMs(600);
    }

    cout << "\nMonitoring finished." << endl;
    showActiveServer(servers, n);
}

// Option 14: statistics of all healing operations
void healingReport(Server* servers[], int n)
{
    int totalDetected = 0;
    int totalHealed = 0;
    int totalEscalated = 0;

    cout << "\n===== SELF-HEALING REPORT =====" << endl;

    for(int i = 0; i < n; i++)
    {
        cout << servers[i]->getName() << ": detected = " << servers[i]->getDetected()
             << ", healed = " << servers[i]->getHealed()
             << ", escalated = " << servers[i]->getEscalated()
             << ", current = " << (servers[i]->isOnline() ? "ONLINE" : "OFFLINE") << endl;

        totalDetected += servers[i]->getDetected();
        totalHealed += servers[i]->getHealed();
        totalEscalated += servers[i]->getEscalated();
    }

    cout << "\nTotal Faults Detected: " << totalDetected << endl;
    cout << "Total Auto-Healed: " << totalHealed << endl;
    cout << "Total Escalated: " << totalEscalated << endl;

    if(totalDetected > 0)
        cout << "Healing Success Rate: " << (totalHealed * 100.0) / totalDetected << "%" << endl;
    else
        cout << "Healing Success Rate: N/A (no faults yet)" << endl;
}

int main()
{
    srand(time(0));

    Server s1(1, "Main Server", true);
    Server s2(2, "Backup Server", true);
    Server s3(3, "Secondary Server", false);

    Server* servers[3] = { &s1, &s2, &s3 };
    HealingLogger logger;

    int choice;

    do
    {
        cout << "\n===== NETWORK MONITORING SYSTEM =====" << endl;
        cout << "1. View Server Status" << endl;
        cout << "2. Turn Server OFFLINE" << endl;
        cout << "3. Turn Server ONLINE" << endl;
        cout << "4. Exit" << endl;
        cout << "5. Network Availability Report" << endl;
        cout << "6. Automatic Failover Check" << endl;
        cout << "7. Network Dashboard" << endl;
        cout << "8. Deployment Simulator" << endl;
        cout << "9. System Health Check" << endl;
        cout << "10. Server Recovery Report" << endl;
        cout << "11. Self-Healing: Auto-Recover Failed Servers" << endl;
        cout << "12. Self-Healing: Continuous Monitor (Simulation)" << endl;
        cout << "13. Self-Healing: Event Log" << endl;
        cout << "14. Self-Healing: Report" << endl;

        cout << "\nEnter Choice: ";

        if(!(cin >> choice))
        {
            cin.clear();
            cin.ignore(10000, '\n');
            choice = -1;
        }

        if(choice == 1)
        {
            cout << "\n--- SERVER STATUS ---" << endl;

            s1.displayStatus();
            cout << endl;

            s2.displayStatus();
            cout << endl;

            s3.displayStatus();
        }

        else if(choice == 2)
        {
            int id;

            cout << "Enter Server ID (1-3): ";
            cin >> id;

            if(id == 1)
                s1.changeStatus(false);
            else if(id == 2)
                s2.changeStatus(false);
            else if(id == 3)
                s3.changeStatus(false);
            else
                cout << "Invalid Server ID!" << endl;
        }

        else if(choice == 3)
        {
            int id;

            cout << "Enter Server ID (1-3): ";
            cin >> id;

            if(id == 1)
                s1.changeStatus(true);
            else if(id == 2)
                s2.changeStatus(true);
            else if(id == 3)
                s3.changeStatus(true);
            else
                cout << "Invalid Server ID!" << endl;
        }

        else if(choice == 5)
        {
            int active = 0;
            int failed = 0;

            if(s1.isOnline())
                active++;
            else
                failed++;

            if(s2.isOnline())
                active++;
            else
                failed++;

            if(s3.isOnline())
                active++;
            else
                failed++;

            float availability = (active * 100.0) / 3;

            cout << "\n--- NETWORK SUMMARY ---" << endl;
            cout << "Total Servers: 3" << endl;
            cout << "Active Servers: " << active << endl;
            cout << "Failed Servers: " << failed << endl;
            cout << "Network Availability: " << availability << "%" << endl;
        }

        else if(choice == 6)
        {
            cout << "\n--- AUTOMATIC FAILOVER CHECK ---" << endl;

            if(s1.isOnline())
            {
                cout << "Main Server is ACTIVE." << endl;
            }
            else if(s2.isOnline())
            {
                cout << "Main Server is DOWN!" << endl;
                cout << "Backup Server Activated!" << endl;
            }
            else if(s3.isOnline())
            {
                cout << "Main and Backup Servers are DOWN!" << endl;
                cout << "Secondary Server Activated!" << endl;
            }
            else
            {
                cout << "All Servers are OFFLINE!" << endl;
            }
        }

        else if(choice == 7)
        {
            int active = 0;
            int failed = 0;

            cout << "\n===== NETWORK DASHBOARD =====" << endl;
            cout << "\nSERVER DETAILS:" << endl;

            s1.displayStatus();
            cout << endl;

            s2.displayStatus();
            cout << endl;

            s3.displayStatus();
            cout << endl;

            if(s1.isOnline()) active++;
            else failed++;

            if(s2.isOnline()) active++;
            else failed++;

            if(s3.isOnline()) active++;
            else failed++;

            float availability = (active * 100.0) / 3;

            cout << "Total Servers: 3" << endl;
            cout << "Active Servers: " << active << endl;
            cout << "Failed Servers: " << failed << endl;
            cout << "Network Availability: " << availability << "%" << endl;
        }

        else if(choice == 8)
        {
            int deployChoice;

            cout << "\n===== DEPLOYMENT SIMULATOR =====" << endl;
            cout << "1. Deploy Application" << endl;
            cout << "2. Rebuild Application" << endl;
            cout << "Enter Choice: ";
            cin >> deployChoice;

            if(deployChoice == 1)
            {
                cout << "\nApplication Deployed Successfully!" << endl;
            }
            else if(deployChoice == 2)
            {
                cout << "\nRebuilding Application..." << endl;
                cout << "Application Rebuilt Successfully!" << endl;
            }
            else
            {
                cout << "Invalid Deployment Choice!" << endl;
            }
        }

        else if(choice == 9)
        {
            cout << "\n===== SYSTEM HEALTH CHECK =====" << endl;

            if(s1.isOnline() && s2.isOnline() && s3.isOnline())
            {
                cout << "System Health: EXCELLENT" << endl;
            }
            else if(s1.isOnline() || s2.isOnline() || s3.isOnline())
            {
                cout << "System Health: WARNING" << endl;
            }
            else
            {
                cout << "System Health: CRITICAL" << endl;
            }
        }

        else if(choice == 10)
        {
            cout << "\n===== SERVER RECOVERY REPORT =====" << endl;

            if(!s1.isOnline())
                cout << "Main Server needs recovery!" << endl;

            if(!s2.isOnline())
                cout << "Backup Server needs recovery!" << endl;

            if(!s3.isOnline())
                cout << "Secondary Server needs recovery!" << endl;

            if(s1.isOnline() && s2.isOnline() && s3.isOnline())
                cout << "All Servers are Healthy!" << endl;
        }

        else if(choice == 11)
        {
            runSelfHealing(servers, 3, logger);
        }

        else if(choice == 12)
        {
            continuousMonitor(servers, 3, logger);
        }

        else if(choice == 13)
        {
            logger.show();
        }

        else if(choice == 14)
        {
            healingReport(servers, 3);
        }

        else if(choice == 4)
        {
            cout << "Thank you for using Network Monitoring System!" << endl;
        }

        else
        {
            cout << "Invalid Choice!" << endl;
        }

    } while(choice != 4);

    return 0;
}
