#include <iostream>
using namespace std;

// 链表节点定义
struct ListNode
{
    int val;
    ListNode* next;
    ListNode() : val(0), next(nullptr) {}
    ListNode(int x) : val(x), next(nullptr) {}
    ListNode(int x, ListNode* next) : val(x), next(next) {}
};

class Solution
{
public:
    ListNode* reorderList(ListNode* head)
    {
        if (!head || !head->next)
            return head;

        // 1. 按奇偶位置拆分链表
        ListNode* odd = head, * even = head->next;
        ListNode* evenHead = even; // 保存偶数链表的头，用于反转

        while (even && even->next)
        {
            odd->next = even->next;
            odd = odd->next;
            even->next = odd->next;
            even = even->next;
        }
        odd->next = NULL;

        // 2. 反转偶数链表
        evenHead = reverseList(evenHead);

        // 3. 合并两个有序链表
        return mergeTwoLists(head, evenHead);
    }

private:
    // 反转链表（LeetCode 206）
    ListNode* reverseList(ListNode* head)
    {
        if (head == nullptr || head->next == nullptr) return head;
        ListNode* n1 = nullptr;
        ListNode* n2 = head;
        ListNode* n3 = head->next;
        while (n2)
        {
            n2->next = n1;
            n1 = n2;
            n2 = n3;
            if (n3)
            {
                n3 = n3->next;
            }
        }
        return n1;
    }

    // 合并两个有序链表（LeetCode 21）
    ListNode* mergeTwoLists(ListNode* l1, ListNode* l2)
    {
        if (l1 == nullptr) return l2;
        if (l2 == nullptr) return l1;

        if (l1->val <= l2->val)
        {
            l1->next = mergeTwoLists(l1->next, l2);
            return l1;
        }
        else
        {
            l2->next = mergeTwoLists(l2->next, l1);
            return l2;
        }
    }
};

// 辅助函数：打印链表
void printList(ListNode* head)
{
    while (head)
    {
        cout << head->val << "->";
        head = head->next;
    }
    cout << "NULL" << endl;
    return;
}

// 测试用例
int main()
{
    // 构造输入链表：1->8->3->6->5->4->7->2->NULL
    ListNode* head = new ListNode(1);
    head->next = new ListNode(8);
    head->next->next = new ListNode(3);
    head->next->next->next = new ListNode(6);
    head->next->next->next->next = new ListNode(5);
    head->next->next->next->next->next = new ListNode(4);
    head->next->next->next->next->next->next = new ListNode(7);
    head->next->next->next->next->next->next->next = new ListNode(2);

    printList(head);

    Solution sol;
    ListNode* res = sol.reorderList(head);

    cout << "输出：";
    printList(res);

    return 0;
}