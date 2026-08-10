#include "Runtime/ApplicationFactory.hpp"

#include <exception>
#include <iostream>

int main() {
    try {
        return kirin::CreateApplication()->Run();
    } catch (const std::exception& exception) {
        std::cerr << "Kirin failed: " << exception.what() << '\n';
        return 1;
    }
}
