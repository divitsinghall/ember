#pragma once

#include <string>

struct GLFWwindow;
class Model;
class Renderer;

constexpr int benchmarkWidth = 1920;
constexpr int benchmarkHeight = 1080;

// Renders `frames` measured frames from a fixed viewpoint after a warmup, writes one CSV row per frame
// to outPath and prints the average and p95 of each column. Prints the error and returns false on failure.
bool runBenchmark(GLFWwindow* window, Renderer& renderer, const Model& model, int frames, const std::string& outPath);
