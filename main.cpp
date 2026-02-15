#include <iostream>
#include <string>
#include <vector>
#include "MorseCore.h" 


int main(int argc, char* argv[]) {
    // We expect 4 arguments: program name, flag, input, output
    if (argc < 4) {
        std::cout << "Usage:\n";
        std::cout << "  " << argv[0] << " --encode mymessage.txt mymessage.wav\n";
        std::cout << "  " << argv[0] << " --decode mymessage.wav mymessage.txt\n";
        return 1;
    }

    std::string flag = argv[1];
    std::string inputFile = argv[2];
    std::string outputFile = argv[3];

    try {
        MorseSystem app; // Initialize Graph

        if (flag == "--encode") {
            app.encode(inputFile, outputFile);
        } 
        else if (flag == "--decode") {
            app.decode(inputFile, outputFile);
        } 
        else {
            std::cerr << "Error: Invalid command '" << flag << "'. Use --encode or --decode.\n";
            return 1;
        }

    } catch (const std::exception& e) {
        std::cerr << "CRITICAL ERROR: " << e.what() << "\n";
        return 1;
    }

    return 0;
}