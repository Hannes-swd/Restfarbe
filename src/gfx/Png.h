#pragma once
#include <cstdint>
#include <string>
#include <vector>
bool readPng(const std::string& path, int& w, int& h, std::vector<uint8_t>& rgba);
bool writePng(const std::string& path, int w, int h, const uint8_t* rgba);   // oberste Zeile zuerst
