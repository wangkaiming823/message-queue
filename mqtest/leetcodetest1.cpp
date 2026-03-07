#include <iostream>
using namespace std;

// 链表节点定义
struct ListNode
{
    int val;
    ListNode *next;
    ListNode() : val(0), next(nullptr) {}
    ListNode(int x) : val(x), next(nullptr) {}
    ListNode(int x, ListNode *next) : val(x), next(next) {}
};

class Solution
{
public:
    ListNode *reorderList(ListNode *head)
    {
        if (!head || !head->next)
            return head;

        // 1. 按奇偶位置拆分链表
        ListNode *odd = head, *even = head->next;
        ListNode *evenHead = even; // 保存偶数链表的头，用于反转

        while (even && even->next)
        {
            odd->next = even->next;
            odd = odd->next;
            even->next = odd->next;
            even = even->next;
        }

        // 2. 反转偶数链表
        evenHead = reverseList(evenHead);

        // 3. 合并两个有序链表
        return mergeTwoLists(head, evenHead);
    }

private:
    // 反转链表（LeetCode 206）
    ListNode *reverseList(ListNode *head)
    {
        ListNode *prev = nullptr, *curr = head;
        while (curr)
        {
            ListNode *next = curr->next;
            curr->next = prev;
            prev = curr;
            curr = next;
        }
        return prev;
    }

    // 合并两个有序链表（LeetCode 21）
    ListNode *mergeTwoLists(ListNode *l1, ListNode *l2)
    {
        ListNode dummy(0);
        ListNode *p = &dummy;
        while (l1 && l2)
        {
            if (l1->val < l2->val)
            {
                p->next = l1;
                l1 = l1->next;
            }
            else
            {
                p->next = l2;
                l2 = l2->next;
            }
            p = p->next;
        }
        p->next = l1 ? l1 : l2;
        return dummy.next;
    }
};

// 辅助函数：打印链表
void printList(ListNode *head)
{
    while (head)
    {
        cout << head->val << "->";
        head = head->next;
    }
    cout << "NULL" << endl;
}

// 测试用例
int main()
{
    // 构造输入链表：1->8->3->6->5->4->7->2->NULL
    ListNode *head = new ListNode(1);
    head->next = new ListNode(8);
    head->next->next = new ListNode(3);
    head->next->next->next = new ListNode(6);
    head->next->next->next->next = new ListNode(5);
    head->next->next->next->next->next = new ListNode(4);
    head->next->next->next->next->next->next = new ListNode(7);
    head->next->next->next->next->next->next->next = new ListNode(2);

    cout << "输入：";
    printList(head);

    Solution sol;
    ListNode *res = sol.reorderList(head);

    cout << "输出：";
    printList(res);

    return 0;
}