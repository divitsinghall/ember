#pragma once

#include <string>

struct GLFWwindow;
class Model;
class Renderer;

constexpr int benchmarkWidth = 1920;
constexpr int benchmarkHeight = 1080;

// Everything that decides a run's numbers; all of it is written to the CSV header.
struct BenchmarkOptions {
    std::string modelPath;
    int shadowSize;
    bool culling;
    int frames;
    std::string outPath;
};

// Renders options.frames measured frames from a fixed viewpoint after a warmup, writes one CSV row per
// frame and prints the average, p50 and p95 of each column. Prints the error and returns false on failure.
// renderer and model must have been created with options.shadowSize and options.modelPath.
bool runBenchmark(GLFWwindow* window, Renderer& renderer, const Model& model, const BenchmarkOptions& options);
