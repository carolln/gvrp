/*
    Esse programa recebe um arquivo de instância gerado com distancia euclidiana em QUILOMETROS (Km)
    e solta um arquivo com longitude e latitude
    o arquivo de distancia euclidiana precisa fornecer primeiro o depot que vai ser considerado a posição
    (0,0). o depot PRECISA ter uma coordenada auxiliar em longitude e latitude para o programa funcionar.
    um exemplo está em instances/example_km.txt
*/

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <iomanip>

constexpr double EARTH_RADIUS = 6371.0;
constexpr double PI = 3.14159265358979323846;

struct Location {
    std::string id;
    char type;
    double x, y;
    double longitude = 0.0;
    double latitude = 0.0;
};

double toRadians(double degrees) {
    return degrees * PI / 180.0;
}

double toDegrees(double radians) {
    return radians * 180.0 / PI;
}

void convertToGeo(
    Location& loc,
    const Location& depot
) {
    double depotLat = toRadians(depot.latitude);
    double depotLon = toRadians(depot.longitude);

    double lat = depotLat + (loc.y - depot.y) / EARTH_RADIUS;

    double lon = depotLon +
        (loc.x - depot.x) /
        (EARTH_RADIUS * std::cos(depotLat));

    loc.latitude = toDegrees(lat);
    loc.longitude = toDegrees(lon);
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0]
                  << " input.txt output.txt\n";
        return 1;
    }

    std::ifstream input(argv[1]);
    std::ofstream output(argv[2]);

    if (!input || !output) {
        std::cerr << "Error opening files\n";
        return 1;
    }

    std::vector<Location> locations;
    std::string line;

    double depotLon, depotLat;

    // Read depot line separately.
    std::getline(input, line); // Header
    std::getline(input, line); // Depot

    {
        std::istringstream iss(line);

        Location depot;
        std::string separator;

        // Format: D d 0, 0 -77.49439265 37.60851245
        if (!(iss >> depot.id >> depot.type
                  >> depot.x >> separator >> depot.y
                  >> depot.longitude >> depot.latitude)) {
            std::cerr << "Invalid depot line\n";
            return 1;
        }

        depotLon = depot.longitude;
        depotLat = depot.latitude;

        locations.push_back(depot);
    }

    // Read remaining locations.
    while (std::getline(input, line)) {
        if (line.empty() || line.find("Q ") == 0)
            break;

        std::istringstream iss(line);

        Location loc;

        if (!(iss >> loc.id >> loc.type >> loc.x >> loc.y))
            continue;

        locations.push_back(loc);
    }

    // Convert all locations using the original depot.
    const Location depot = locations[0];

    for (auto& loc : locations) {
        if (loc.id == depot.id)
            continue;

        convertToGeo(loc, depot);
    }

    // Output geographic dataset.
    output << "ID\tType\tLongitude\tLatitude\n";
    output << std::fixed << std::setprecision(8);

    for (const auto& loc : locations) {
        output << loc.id << '\t'
               << loc.type << '\t'
               << loc.longitude << '\t'
               << loc.latitude << '\n';
    }

    // VRP parameters.
    output << "\n"
           << "Q Vehicle fuel tank capacity /60/\n"
           << "r fuel consumption rate /0.2/\n"
           << "TL TourLength /11/\n"
           << "v average Velocity /40/\n"
           << "m numVeh /3/\n";

    std::cout << "Converted " << locations.size()
              << " locations successfully.\n";
}