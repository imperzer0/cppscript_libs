// Test if including headers more than once will break linking.

#undef  NDEBUG

#include <cppscript/Args.h>
#include <cppscript/Env.h>
#include <cppscript/Exec.h>
#include <cppscript/IOUtils.h>
#include <cppscript/Log.h>
#include <cppscript/Manifest.h>

void dummy_fn()
{
    ERR << "";
}
