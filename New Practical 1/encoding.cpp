#include <iostream>
#include <string>
using namespace std;

int main() {
    string bits;
    cin >> bits;

    int nrzi = -1, ami = 1, diff = -1;

    cout << "Bit\tUni\tPolar\tNRZ-I\tAMI\tManch\tDiffManch\n";

    for (char bit : bits) {
        bool one = (bit == '1');

        if (one) nrzi = -nrzi;
        int amiOutput = one ? ami : 0;
        if (one) ami = -ami;

        if (!one) diff = -diff;
        string diffPair = (diff == 1) ? "+-" : "-+";
        diff = -diff;

        cout << bit << '\t'
             << (one ? 1 : 0) << '\t'
             << (one ? 1 : -1) << '\t'
             << nrzi << '\t'
             << amiOutput << '\t'
             << (one ? "-+" : "+-") << '\t'
             << diffPair << '\n';
    }
}