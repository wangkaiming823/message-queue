#include <vector>
#include <string>
#include <stack>
#include <cctype>
using namespace std;

class Solution
{
public:
    int calculate(string s)
    {
        int i = 0, n = s.size();
        stack<long long> st; // 存储待加减的数字（用long long防溢出）
        char op = '+';       // 记录当前数字的「前一个运算符」，初始为+
        long long num = 0;   // 缓存当前提取的数字

        while (i < n)
        {
            if (s[i] == ' ')
            {
                i++;
            }
            else if (s[i] >= '0' && s[i] <= '9')
            {
                num = 0;
                while (i < n && s[i] >= '0' && s[i] <= '9')
                {
                    num = num * 10 + (s[i] - '0');
                    i++;
                }
                // 根据前一个运算符，处理当前数字（核心：优先级体现）
                if (op == '+')
                {
                    st.push(num); // 加：数字直接入栈
                }
                else if (op == '-')
                {
                    st.push(-num); // 减：负数入栈
                }
                else if (op == '*')
                {
                    long long top = st.top();
                    st.pop();
                    st.push(top * num); // 乘：栈顶×当前数，结果入栈
                }
                else if (op == '/')
                {
                    long long top = st.top();
                    st.pop();
                    st.push(top / num); // 除：栈顶÷当前数，结果入栈
                }
            }
            // 2. 遇到左括号：递归计算括号内的结果（核心：层级隔离）
            else if (s[i] == '(')
            {
                int j = i, cnt = 0;
                // 找到匹配的右括号（处理括号嵌套）
                while (i < n)
                {
                    if (s[i] == '(')
                        cnt++;
                    if (s[i] == ')')
                        cnt--;
                    if (cnt == 0)
                        break;
                    i++;
                }
                // 递归计算括号内的子串
                num = calculate(s.substr(j + 1, i - j - 1));
                // 用括号内的结果，按前一个运算符处理（和普通数字一样）
                if (op == '+')
                {
                    st.push(num);
                }
                else if (op == '-')
                {
                    st.push(-num);
                }
                else if (op == '*')
                {
                    long long top = st.top();
                    st.pop();
                    st.push(top * num);
                }
                else if (op == '/')
                {
                    long long top = st.top();
                    st.pop();
                    st.push(top / num);
                }
                i++;
            }
            // 3. 遇到运算符：更新op（记录下一个数字的运算符）
            else if (s[i] == '+' || s[i] == '-' || s[i] == '*' || s[i] == '/')
            {
                op = s[i];
                i++;
            }
        }

        // 4. 最终：栈内所有数字求和（加减已转为正负，乘除已计算）
        long long res = 0;
        while (!st.empty())
        {
            res += st.top();
            st.pop();
        }
        return (int)res;
    }
};