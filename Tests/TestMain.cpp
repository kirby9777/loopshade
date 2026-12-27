#include <cmath>
#include <iostream>
#include <string>
#include <vector>

int gFailures = 0;
int gChecks = 0;

void check(bool condition, const std::string& message)
{
    ++gChecks;
    if (!condition)
    {
        ++gFailures;
        std::cerr << "FAIL: " << message << "\n";
    }
}

void checkNear(double actual, double expected, double tol, const std::string& message)
{
    check(std::abs(actual - expected) <= tol,
          message + " (got " + std::to_string(actual) + ", expected " + std::to_string(expected) + ")");
}

void runSlicerTests();
void runVariationTests();
void runLoopEngineTests();

int main()
{
    runSlicerTests();
    runVariationTests();
    runLoopEngineTests();

    std::cout << gChecks << " checks, " << gFailures << " failures\n";
    return gFailures == 0 ? 0 : 1;
}
