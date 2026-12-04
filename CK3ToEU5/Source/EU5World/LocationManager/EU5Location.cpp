#include "EU5Location.h"
#include <numeric>

double EU5::Location::getPopulation() const
{
	return std::accumulate(pops.begin(), pops.end(), 0.0, [](const double sum, const Pop& pop) {
		return sum + pop.size;
	});
}
