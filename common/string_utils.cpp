#include "string_utils.h"
#include <cctype>
#include <algorithm>

std::string StringUtils::to_lower(const std::string &s)
{
	std::string res = s;
	std::transform(res.begin(), res.end(), res.begin(),
		       [](unsigned char c) { return std::tolower(c); });
	return res;
}
