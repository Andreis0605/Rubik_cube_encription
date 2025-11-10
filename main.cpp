#include "ppm_io.hpp"
#include "rubik_cube_crypto.hpp"
#include <iostream>
#include <chrono>

int main() {
    try {
        ppm::PPMImage img = ppm::read("8ktest.ppm");


        //start a timer here
        auto start = std::chrono::high_resolution_clock::now();

        // Encrypt and save
        rubik::Key key = rubik::encrypt(img, 8, 10);
        ppm::write("encrypted.ppm", img.R, img.G, img.B);
        std::cout << "Encrypted image saved as encrypted.ppm\n";

        //print key info
        std::cout << "Encryption Key Info:\n";
        std::cout << "Row Keys (Kr): ";
        for (const auto& kr : key.Kr) {
            std::cout << kr << " ";
        }
        std::cout << "\nColumn Keys (Kc): ";
        for (const auto& kc : key.Kc) {
            std::cout << kc << " ";
        }
        std::cout << "\n";

        //stop the timer and print the duration
        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> duration = end - start;
        std::cout << "Encryption took " << duration.count() << " seconds\n";

        //start a timer here
        start = std::chrono::high_resolution_clock::now();

        // Decrypt using same key
        ppm::PPMImage enc = ppm::read("encrypted.ppm");
        rubik::decrypt(enc, key);
        ppm::write("decrypted.ppm", enc.R, enc.G, enc.B);

        //stop the timer and print the duration
        end = std::chrono::high_resolution_clock::now();
        duration = end - start;
        std::cout << "Decryption took " << duration.count() << " seconds\n";
        std::cout << "Decrypted image saved as decrypted.ppm\n";
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
    }
}
