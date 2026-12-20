#include "vectorforge/metrics.hpp"
#include <cmath>
#include <iostream>

static int failures = 0;

static void check(bool ok, const char* name) {
    if (!ok) { std::cout << "FAIL: " << name << "\n"; ++failures; }
}
static bool near(float x, float y) { return std::fabs(x - y) < 1e-4f; }

int main() {
    using namespace vf;
    float a[] = {1, 2, 3}, b[] = {4, 5, 6};
    check(near(dot_product(a, b, 3), 32.0f), "dot");
    check(near(norm(a, 3), std::sqrt(14.0f)), "norm");
    check(near(euclidean_distance_squared(a, b, 3), 27.0f), "euclid squared");
    check(near(euclidean_distance(a, b, 3), std::sqrt(27.0f)), "euclid");
    check(near(cosine_similarity(a, b, 3), 0.974632f), "cosine general");

    float x[] = {1, 0}, y[] = {0, 1}, z[] = {-1, 0}, p[] = {1, 2}, q[] = {2, 4}, o[] = {0, 0};
    check(near(cosine_similarity(x, y, 2), 0.0f), "cosine orthogonal");
    check(near(cosine_similarity(x, z, 2), -1.0f), "cosine opposite");
    check(near(cosine_similarity(p, q, 2), 1.0f), "cosine same direction");
    check(near(cosine_similarity(x, o, 2), 0.0f), "cosine zero vector");

    check(near(distance(Metric::Cosine, p, q, 2), 0.0f), "distance cosine");
    check(near(distance(Metric::Euclidean, a, b, 3), 27.0f), "distance euclid");
    check(near(distance(Metric::DotProduct, a, b, 3), -32.0f), "distance dot");

    if (failures == 0) std::cout << "All metric tests passed\n";
    return failures;
}