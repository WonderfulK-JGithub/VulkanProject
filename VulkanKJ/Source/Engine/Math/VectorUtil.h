#pragma once
#include <complex>
#include <glm/detail/type_vec1.hpp>

namespace Wonder
{
    template<typename T>
    T GetManhattanDistance(const glm::vec<2, T>& a,const glm::vec<2, T>& b)
    {
        return std::abs(a.x - b.x) + std::abs(a.y - b.y);
    }

    template<int D, typename T>
    glm::vec<D,T> Lerp(const glm::vec<D,T>& a, const glm::vec<D,T>& b, float t)
    {
        return a + (b - a) * t;
    }
}
