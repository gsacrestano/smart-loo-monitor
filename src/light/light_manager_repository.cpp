#include "light_manager_repository.h"
#include <Preferences.h>

namespace
{
    Preferences prefs;
    constexpr const char *NAMESPACE = "SMART-LOO";
    constexpr const char *KEY_VALUE = "TIME_VAL";
    bool started = false;
    void begin()
    {
        if (prefs.begin(NAMESPACE, false))
        {
            prefs.getUInt(KEY_VALUE, 0);
            prefs.end();
            started = true;
        }
    }
}

namespace light_manager_repository
{
    int update_time(int value)
    {
        if (!started)
            begin();
        if (!prefs.begin(NAMESPACE, false))
            return -1;
        prefs.putInt(KEY_VALUE, value);
        int val = prefs.getUInt(KEY_VALUE);
        prefs.end();
        return val;
    }

    int get_time()
    {
        if (!started)
            begin();
        if (!prefs.begin(NAMESPACE, true))
            return -1;
        int val = prefs.getUInt(KEY_VALUE);
        prefs.end();
        return val;
    }
}