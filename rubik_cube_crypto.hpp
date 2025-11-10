#pragma once
#include <vector>
#include <random>
#include <numeric>
#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include "ppm_io.hpp"

namespace rubik {

using Matrix = std::vector<std::vector<uint8_t>>;

struct Key {
    std::vector<int> Kr;  // Row keys
    std::vector<int> Kc;  // Column keys
    int iter_max;
};

// --- Utility functions ---

inline int rotate180(int n) {
    int result = 0;
    while (n > 0) {
        result = (result << 1) | (n & 1);
        n >>= 1;
    }
    return result;
}

inline void roll_vector(std::vector<uint8_t>& v, int shift) {
    int len = v.size();
    if (len == 0) return;
    shift = ((shift % len) + len) % len;
    std::rotate(v.begin(), v.end() - shift, v.end());
}

inline Key create_key(int m, int n, int alpha, int iter_max) {
    Key key;
    key.iter_max = iter_max;
    std::mt19937 gen(std::random_device{}());
    std::uniform_int_distribution<int> dist(0, (1 << alpha) - 1);
    key.Kr.resize(m);
    key.Kc.resize(n);
    for (int i = 0; i < m; ++i) key.Kr[i] = dist(gen);
    for (int j = 0; j < n; ++j) key.Kc[j] = dist(gen);
    return key;
}

// --- Core transformations ---

inline void roll_rows(Matrix& R, Matrix& G, Matrix& B,
                      const Key& key, bool encrypt_flag) {
    int dir = encrypt_flag ? 1 : -1;
    int m = R.size();
    int n = R[0].size();
    for (int i = 0; i < m; ++i) {
        int rMod = std::accumulate(R[i].begin(), R[i].end(), 0) % 2;
        int gMod = std::accumulate(G[i].begin(), G[i].end(), 0) % 2;
        int bMod = std::accumulate(B[i].begin(), B[i].end(), 0) % 2;
        int shift = key.Kr[i];
        roll_vector(R[i], dir * ((rMod == 0) ? -shift : shift));
        roll_vector(G[i], dir * ((gMod == 0) ? -shift : shift));
        roll_vector(B[i], dir * ((bMod == 0) ? -shift : shift));
    }
}

inline void roll_columns(Matrix& R, Matrix& G, Matrix& B,
                         const Key& key, bool encrypt_flag) {
    int dir = encrypt_flag ? 1 : -1;
    int m = R.size();
    int n = R[0].size();

    for (int j = 0; j < n; ++j) {
        int rSum = 0, gSum = 0, bSum = 0;
        for (int i = 0; i < m; ++i) {
            rSum += R[i][j];
            gSum += G[i][j];
            bSum += B[i][j];
        }
        int rMod = rSum % 2, gMod = gSum % 2, bMod = bSum % 2;

        std::vector<uint8_t> colR(m), colG(m), colB(m);
        for (int i = 0; i < m; ++i) {
            colR[i] = R[i][j];
            colG[i] = G[i][j];
            colB[i] = B[i][j];
        }

        int shift = key.Kc[j];
        roll_vector(colR, dir * ((rMod == 0) ? -shift : shift));
        roll_vector(colG, dir * ((gMod == 0) ? -shift : shift));
        roll_vector(colB, dir * ((bMod == 0) ? -shift : shift));

        for (int i = 0; i < m; ++i) {
            R[i][j] = colR[i];
            G[i][j] = colG[i];
            B[i][j] = colB[i];
        }
    }
}

inline void xor_pixels(Matrix& R, Matrix& G, Matrix& B, const Key& key) {
    int m = R.size();
    int n = R[0].size();

    for (int i = 0; i < m; ++i) {
        for (int j = 0; j < n; ++j) {
            int xor1 = (i % 2 == 1) ? key.Kc[j] : rotate180(key.Kc[j]);
            int xor2 = (j % 2 == 0) ? key.Kr[i] : rotate180(key.Kr[i]);
            R[i][j] ^= (xor1 ^ xor2);
            G[i][j] ^= (xor1 ^ xor2);
            B[i][j] ^= (xor1 ^ xor2);
        }
    }
}

// --- Encryption / Decryption ---

inline Key encrypt(ppm::PPMImage& img, int alpha = 8, int iter_max = 10) {
    Key key = create_key(img.height, img.width, alpha, iter_max);

    for (int i = 0; i < iter_max; ++i) {
        roll_rows(img.R, img.G, img.B, key, true);
        roll_columns(img.R, img.G, img.B, key, true);
        xor_pixels(img.R, img.G, img.B, key);
    }

    return key;
}

inline void decrypt(ppm::PPMImage& img, const Key& key) {
    for (int i = 0; i < key.iter_max; ++i) {
        xor_pixels(img.R, img.G, img.B, key);
        roll_columns(img.R, img.G, img.B, key, false);
        roll_rows(img.R, img.G, img.B, key, false);
    }
}

} // namespace rubik
