#ifndef _COMMON_H_
#define _COMMON_H_

#include <string>

#ifndef PROJECT_DIR
#define PROJECT_DIR "."
#endif

inline std::string projectPath(const std::string &relativePath) {
	return std::string(PROJECT_DIR) + "/" + relativePath;
}

#endif
