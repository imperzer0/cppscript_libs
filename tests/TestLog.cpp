#include <iostream>

#include "cppscript/Log.h"

int main()
{
    std::vector<std::vector<int>> vec{{1, 2, 3}, {5}, {3}, {2, 3, 6, 4, 7}, {3, 5, 2, 6}};
    (ERR << "Ok. ").Print_Array(vec) << " end" << Endl;

    DBG << "Dbg" << Endl;
    INF << "Inf" << Endl;
    WRN << "Wrn" << Endl;
    ERR << "Err" << Endl;

    return 0;
}
