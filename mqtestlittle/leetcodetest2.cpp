#include <iostream>
using namespace std;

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
        // 拆分后：odd链表是 1->3->5->7，even链表是 8->6->4->2

        // 2. 反转偶数链表
        evenHead = reverseList(evenHead);
        // 反转后 evenHead 是 2->4->6->8

        // 3. 迭代版交替合并，绝对不会形成环
        ListNode dummy(0);
        ListNode *curr = &dummy;
        ListNode *p1 = head;    // 奇数链表
        ListNode *p2 = evenHead;// 反转后的偶数链表
        while (p1 || p2)
        {
            if (p1)
            {
                curr->next = p1;
                curr = curr->next;
                p1 = p1->next;
            }
            if (p2)
            {
                curr->next = p2;
                curr = curr->next;
                p2 = p2->next;
            }
        }
        return dummy.next;
    }

private:
    // 迭代版反转链表，更稳妥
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