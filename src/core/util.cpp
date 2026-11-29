#include "util.h"
#include <iostream>
#include <cstring>

using namespace std;

int clampInt(int val, int minVal, int maxVal)
{
    if (val < minVal)
        return minVal;
    if (val > maxVal)
        return maxVal;
    return val;
}

bool stringEquals(const char* a, const char* b)
{
    if (a == 0 && b == 0)
        return true;
    if (a == 0 || b == 0)
        return false;

    int i = 0;
    while (a[i] != '\0' && b[i] != '\0')
    {
        if (a[i] != b[i])
            return false;
        i++;
    }
    return (a[i] == '\0' && b[i] == '\0');
}

void printHeader(const char* title)
{
    cout << "========= ";
    if (title != 0)
        cout << title;
    cout << " =========" << endl;
}

void clearScreen()
{
    for (int i = 0; i < 30; i++)
        cout << endl;
}

void trimWhitespace(char* str)
{
    if (str == 0)
        return;
    if (str[0] == '\0')
        return;

    int start = 0;
    int end = (int)strlen(str) - 1;

    while (str[start] != '\0' &&
           (str[start] == ' ' || str[start] == '\t' ||
            str[start] == '\n' || str[start] == '\r'))
    {
        start++;
    }

    if (str[start] == '\0')
    {
        str[0] = '\0';
        return;
    }

    while (end >= start &&
           (str[end] == ' ' || str[end] == '\t' ||
            str[end] == '\n' || str[end] == '\r'))
    {
        end--;
    }

    int newLength = end - start + 1;
    for (int i = 0; i < newLength; i++)
        str[i] = str[start + i];
    str[newLength] = '\0';
}
