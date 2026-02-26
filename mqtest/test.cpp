#include <vector>
#include <stack>
#include <algorithm>
using namespace std;

class QuickSort
{
public:
    vector<int> sortArray(vector<int> &nums)
    {
        if (nums.size() <= 1)
            return nums;
        // 递归版（面试优先写递归，逻辑清晰，补充非递归版作为优化）
        quickSortRecursive(nums, 0, nums.size() - 1);
        // 非递归版（可选，应对栈溢出）
        // quickSortNonRecursive(nums, 0, nums.size() - 1);
        return nums;
    }

private:
    // 插入排序（小区间优化用）
    void insertSort(vector<int> &nums, int left, int right)
    {
        for (int i = left + 1; i <= right; ++i)
        {
            int tmp = nums[i];
            int j = i - 1;
            while (j >= left && nums[j] > tmp)
            {
                nums[j + 1] = nums[j];
                --j;
            }
            nums[j + 1] = tmp;
        }
    }

    // 三数取中法选基准值（left、mid、right 选中间值）
    int getPivot(vector<int> &nums, int left, int right)
    {
        int mid = left + (right - left) / 2;
        // 交换使 nums[left] <= nums[mid] <= nums[right]
        if (nums[left] > nums[mid])
            swap(nums[left], nums[mid]);
        if (nums[left] > nums[right])
            swap(nums[left], nums[right]);
        if (nums[mid] > nums[right])
            swap(nums[mid], nums[right]);
        // 基准值放到 right-1 位置（避免边界判断）
        swap(nums[mid], nums[right - 1]);
        return nums[right - 1];
    }

    // 三路划分（处理重复元素）：[left, lt] < pivot，[lt+1, gt-1] = pivot，[gt, right] > pivot
    void threeWayPartition(vector<int> &nums, int left, int right, int &lt, int &gt)
    {
        int pivot = getPivot(nums, left, right);
        lt = left - 1; // 小于区右边界
        gt = right;    // 大于区左边界
        int i = left;  // 当前遍历指针

        while (i < gt)
        {
            if (nums[i] < pivot)
            {
                swap(nums[++lt], nums[i++]);
            }
            else if (nums[i] > pivot)
            {
                swap(nums[--gt], nums[i]);
            }
            else
            {
                ++i;
            }
        }
        // 把 pivot 放到大于区左边界（合并等于区）
        swap(nums[gt], nums[right - 1]);
        ++gt;
    }

    // 递归版快排（核心）
    void quickSortRecursive(vector<int> &nums, int left, int right)
    {
        // 优化1：小区间（<=10）用插入排序
        if (right - left + 1 <= 10)
        {
            insertSort(nums, left, right);
            return;
        }

        int lt, gt;
        // 优化2：三路划分处理重复元素
        threeWayPartition(nums, left, right, lt, gt);
        // 递归处理小于区和大于区（等于区无需处理）
        quickSortRecursive(nums, left, lt);
        quickSortRecursive(nums, gt, right);
    }

    // 非递归版快排（优化3：避免递归栈溢出）
    void quickSortNonRecursive(vector<int> &nums, int left, int right)
    {
        stack<pair<int, int>> st;
        st.push({left, right});

        while (!st.empty())
        {
            auto [l, r] = st.top();
            st.pop();

            if (r - l + 1 <= 10)
            {
                insertSort(nums, l, r);
                continue;
            }

            int lt, gt;
            threeWayPartition(nums, l, r, lt, gt);
            // 先压入右区间，再压入左区间（保证左区间先处理，和递归逻辑一致）
            if (gt < r)
                st.push({gt, r});
            if (lt > l)
                st.push({l, lt});
        }
    }
};

// 测试用例（面试时可简单写）
int main()
{
    QuickSort qs;
    vector<int> nums = {3, 1, 4, 1, 5, 9, 2, 6, 5, 3, 5};
    vector<int> res = qs.sortArray(nums);
    for (int num : res)
        cout << num << " "; // 输出：1 1 2 3 3 4 5 5 5 6 9
    return 0;
}