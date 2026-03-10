#include <iostream>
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
        // 外层循环：代表摸牌的过程
        // i 指向当前要插入的那张牌（未排序部分的第一个元素）
        // 从 left+1 开始，因为单独一张牌 (left) 本身就是有序的
        for (int i = left + 1; i <= right; i++)
        {
            // 1. 摸到一张新牌，先记下它的值
            int tmp = nums[i];

            // 2. j 指向有序序列中最后一张牌（也就是当前 i 前面那张牌）
            int j = i - 1;

            // 3. 内层循环：在有序序列中为新牌找位置
            // 条件：只要还没走到头 (j >= left)，并且当前这张牌比新牌大
            while (j >= left && nums[j] > tmp)
            {
                // 把这张比新牌大的牌往后移动一位（腾出空间）
                nums[j + 1] = nums[j];
                // 继续向左移动，比较下一张牌
                j--;
            }

            // 4. 循环结束，找到了新牌该放的位置（j+1）
            // 为什么是 j+1？因为当循环结束时，要么 j < left（到头了），
            // 要么 nums[j] <= tmp，所以新牌应该插在 nums[j] 的后面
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
 
    // 最大优化2
    // 三路划分（处理重复元素）：[left, less] < pivot，[less+1, more-1] = pivot，[more, right] > pivot
    void threeWayPartition(vector<int> &nums, int left, int right, int &less, int &more)
    {
        int pivot = getPivot(nums, left, right); // pivot 被藏在了 right-1 位置
        less = left - 1;                         // 小于区右边界（初始为空）
        more = right;                            // 大于区左边界（初始指向最后一个元素）
        int current = left;                      // 当前遍历指针

        while (current < more) // 只要当前指针还没遇到大于区
        {
            if (nums[current] < pivot)
            {
                // 情况1：当前元素 < pivot → 扔到左边的小于区
                swap(nums[++less], nums[current++]);
            }
            else if (nums[current] > pivot)
            {
                // 情况2：当前元素 > pivot → 扔到右边的大于区
                swap(nums[--more], nums[current]); // 注意：这里 current 不增加！
            }
            else
            {
                // 情况3：当前元素 == pivot → 留在中间，继续往前走
                current++;
            }
        }

        // 最后，把藏在 right-1 的 pivot 换到大于区的左边
        swap(nums[more], nums[right - 1]);
        more++; // 调整大于区的起始位置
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

        int less, more;
        // 优化2：三路划分处理重复元素
        threeWayPartition(nums, left, right, less, more);
        // 递归处理小于区和大于区（等于区无需处理）
        quickSortRecursive(nums, left, less);
        quickSortRecursive(nums, more, right);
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

            int less, more;
            threeWayPartition(nums, l, r, less, more);
            // 先压入右区间，再压入左区间（保证左区间先处理，和递归逻辑一致）
            if (more < r)
                st.push({more, r});
            if (less > l)
                st.push({l, less});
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