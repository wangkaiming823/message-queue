#include <iostream>
#include <vector>
#include <algorithm>
#include <string>
#include <sstream>
using namespace std;

class Solution
{
public:
    int maxLessThenNGreedy(int n, vector<int> &nums)
    {
        // 预处理：排序nums，方便后续查找
        sort(nums.begin(), nums.end());
        // 把n转为字符串，逐位处理
        string str = to_string(n);
        string ans;
        bool sameFlag = true; // 标记是否全程和n的每一位完全匹配

        for (int i = 0; i < str.size(); i++)
        {
            int c = str[i] - '0'; // 当前位的数字

            // 阶段1：尝试匹配当前位
            if (find(c, nums))
            {
                ans += (char)(c + '0');
            }
            else
            {
                sameFlag = false; // 某一位不匹配，标记为false
                // 阶段2：找比当前位小的最大数字
                int lessThen = findLessThen(c, nums);
                if (lessThen >= 0)
                {
                    ans += (char)(lessThen + '0');
                    // 后续位全部填充nums的最大值
                    while (i + 1 < str.size())
                    {
                        ans += (char)(nums.back() + '0');
                        i++;
                    }
                }
                else
                {
                    // 阶段3：找不到更小的数字，构造少一位的数，全填最大值
                    ans = string(str.size() - 1, (char)(nums.back() + '0'));
                    break;
                }
            }
        }

        // 特殊情况：全程匹配（构造的数等于n），需降级为少一位的数
        if (sameFlag)
        {
            ans = string(str.size() - 1, (char)(nums.back() + '0'));
        }

        // 处理空字符串（如n=1，nums=[2]，此时ans为空，返回0）
        if (ans.empty())
            return 0;

        // 字符串转整数返回
        stringstream ss(ans);
        int res;
        ss >> res;
        return res;

        // return atoi(ans.c_str()); //这样有溢出的风险
    }

private:
    // 检查nums中是否包含target
    bool find(int target, vector<int> &nums)
    {
        for (int num : nums)
        {
            if (num == target)
            {
                return true;
            }
        }
        return false;
    }

    // 找nums中比target小的最大数字，不存在返回-1
    int findLessThen(int target, vector<int> &nums)
    {
        int ans = -1;
        for (int num : nums)
        {
            if (num >= target)
            {
                break; // 排序后，后续数更大，直接退出
            }
            ans = num;
        }
        return ans;
    }
};

// 测试用例
int main()
{
    Solution sol;
    // 测试1：n=123，nums=[1,2,4] → 预期输出122
    vector<int> nums1 = {1, 2, 4};
    cout << sol.maxLessThenNGreedy(123, nums1) << endl;

    // 测试2：n=200，nums=[1,9] → 预期输出199
    vector<int> nums2 = {1, 9};
    cout << sol.maxLessThenNGreedy(200, nums2) << endl;

    // 测试3：n=111，nums=[1] → 预期输出11（因为111等于n，降级为2位）
    vector<int> nums3 = {1};
    cout << sol.maxLessThenNGreedy(111, nums3) << endl;

    return 0;
}