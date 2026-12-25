#include <cppscript/Log.h>

int main()
{
    std::vector<std::vector<int>> vec{{1, 2, 3}, {5}, {3}, {2, 3, 6, 4, 7}, {3, 5, 2, 6}};
    (ERR << "Ok. ").Print_Array(vec) << " end" << cs::Endl;

    DBG << "Dbg" << cs::Endl;
    INF << "Inf" << cs::Endl;
    WRN << "Wrn" << cs::Endl;
    ERR << "Err" << cs::Endl;

    return 0;
}
