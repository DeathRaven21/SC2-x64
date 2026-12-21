#include "../src/moho/GridLine.h"
#include "float_fixture.h"
#include <algorithm>
#include <cmath>
using Grid = Moho::GridLine;
using Samples = Moho::LineSamples;
using Point = Samples::Point;

static int Floor(float x) { return Moho::FloorToInt(x); }
static int Round(float x) { return Moho::RoundToInt(x); }
static Point Pair(int x, int y) { return {x,y}; }
static float Absolute(float x) { return std::fabs(x); }
static float Maximum(float x, float y) { return std::max(x, y); }
static Grid StartGrid(float x0, float y0, float x1, float y1, int size) { return {x0,y0,x1,y1,size}; }
static void SetSize(Grid& g, int size) { g.SetCellSize(size); }
static Samples StartSamples(float x0, float y0, float x1, float y1, float step) { return {x0,y0,x1,y1,step}; }
static Point Rounded(const Samples& s) { return s.RoundedPoint(); }
static void Advance(Samples& s) { s.Advance(); }

#include "gridline_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? std::atoi(argv[1]) : 5000); }
