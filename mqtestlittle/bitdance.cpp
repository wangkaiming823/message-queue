#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <set>
using namespace std;

// string findMaxLessThanN(string n, vector<int> digits)
// {
//     // 将数字转换为字符集合，方便比较
//     set<char> digitSet;
//     for (int d : digits)
//     {
//         digitSet.insert(d + '0');
//     }

//     int len = n.length();
//     string result(len, '0');
//     bool found = false;

//     // 从高位到低位尝试
//     for (int i = 0; i < len; i++)
//     {
//         char currentDigit = n[i];

//         // 如果已经找到了更小的位，后面都用最大数字填充
//         if (found)
//         {
//             // 后面全部用最大数字填充
//             for (int j = i; j < len; j++)
//             {
//                 result[j] = *digitSet.rbegin(); // 最大数字
//             }
//             break;
//         }

//         // 尝试在当前位放一个小于等于当前数字的数
//         bool digitPlaced = false;

//         // 从大到小尝试所有可能的数字
//         for (auto it = digitSet.rbegin(); it != digitSet.rend(); ++it)
//         {
//             char d = *it;

//             if (d < currentDigit)
//             {
//                 // 找到一个小于当前位的数字
//                 result[i] = d;
//                 digitPlaced = true;
//                 found = true;

//                 // 后面的位置全部用最大数字填充
//                 for (int j = i + 1; j < len; j++)
//                 {
//                     result[j] = *digitSet.rbegin();
//                 }
//                 break;
//             }
//             else if (d == currentDigit)
//             {
//                 // 等于当前位，可以尝试
//                 result[i] = d;
//                 digitPlaced = true;

//                 // 检查后面是否可能
//                 // 如果这是最后一位，需要确保整体小于n
//                 if (i == len - 1)
//                 {
//                     // 最后一位相等，但我们需要小于n，所以需要回溯
//                     // 这里我们实际上不应该使用这个相等的数，而是应该找一个更小的
//                     // 但为了简化，我们继续，后面会处理
//                 }
//                 break;
//             }
//         }

//         // 如果当前位找不到合适的数字，需要回溯
//         if (!digitPlaced)
//         {
//             // 回溯到上一位，找一个更小的数字
//             int j = i - 1;
//             while (j >= 0)
//             {
//                 // 在上一位找一个比当前数字小的最大数字
//                 char prevDigit = result[j];

//                 // 在digitSet中找到比prevDigit小的最大数字
//                 char smallerDigit = 0;
//                 for (auto it = digitSet.rbegin(); it != digitSet.rend(); ++it)
//                 {
//                     if (*it < prevDigit)
//                     {
//                         smallerDigit = *it;
//                         break;
//                     }
//                 }

//                 if (smallerDigit != 0)
//                 {
//                     result[j] = smallerDigit;
//                     found = true;

//                     // 后面全部用最大数字填充
//                     for (int k = j + 1; k < len; k++)
//                     {
//                         result[k] = *digitSet.rbegin();
//                     }
//                     break;
//                 }
//                 j--;
//             }

//             // 如果回溯到开头都找不到，说明需要减少位数
//             if (j < 0)
//             {
//                 // 构造一个位数少1的最大数
//                 result = string(len - 1, *digitSet.rbegin());
//             }
//             break;
//         }
//     }

//     return result;
// }

// // 处理数字输入的情况
// int findMaxLessThanN(int n, vector<int> digits)
// {
//     string numStr = to_string(n);
//     string result = findMaxLessThanN(numStr, digits);

//     // 处理前导零的情况
//     if (result.empty() || result[0] == '0')
//     {
//         // 如果结果以0开头，说明没有合适的数，返回-1或0
//         return 0;
//     }

//     return stoi(result);
// }




// 更优化的解法：使用深度优先搜索
string findMaxLessThanN_DFS(string n, vector<int> digits)
{
    sort(digits.begin(), digits.end());
    int len = n.size();
    string result;

    // 尝试构造与原数相同位数的数
    function<bool(int, bool, string &)> dfs = [&](int pos, bool isLimit, string &current) -> bool
    {
        if (pos == len)
        {
            // 成功构造了一个数
            result = current;
            return true;
        }

        char limit = isLimit ? n[pos] : '9';

        // 从大到小尝试
        for (int i = digits.size() - 1; i >= 0; i--)
        {
            char d = digits[i] + '0';

            if (d <= limit)
            {
                current.push_back(d);
                bool nextLimit = isLimit && (d == limit);

                if (dfs(pos + 1, nextLimit, current))
                {
                    return true;
                }

                current.pop_back();
            }
        }

        return false;
    };

    string current;
    if (!dfs(0, true, current))
    {
        // 如果找不到相同位数的，则用位数少1的最大数
        result = string(len - 1, digits.back() + '0');
    }

    return result;
}

int main()
{
    // 测试用例
    int n = 23121;
    vector<int> digits = {2, 4, 9};

    string result2 = findMaxLessThanN_DFS(to_string(n), digits);

    cout << "n = " << n << ", digits = {2,4,9}" << endl;
    cout << "方法2结果: " << result2 << endl;

    // 更多测试
    vector<pair<int, vector<int>>> testCases = {
        {99, {1, 2, 3}},
        {1000, {1, 2, 3, 4}},
        {5432, {5, 4, 3}},
        {123, {9, 8, 7}}};

    for (auto &test : testCases)
    {
        cout << "\n测试: n = " << test.first << ", digits = {";
        for (int d : test.second)
            cout << d << " ";
        cout << "}" << endl;
        cout << "结果: " << findMaxLessThanN_DFS(to_string(test.first), test.second) << endl;
    }

    return 0;
}