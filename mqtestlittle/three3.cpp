#include <iostream>
#include <queue>
using namespace std;

// 二叉树节点定义
struct TreeNode
{
    int val;
    TreeNode *left;
    TreeNode *right;
    TreeNode() : val(0), left(nullptr), right(nullptr) {}
    TreeNode(int x) : val(x), left(nullptr), right(nullptr) {}
};

// 方法1：递归翻转
class SolutionRec
{
public:
    TreeNode *invertTree(TreeNode *root)
    {
        if (root == nullptr) return nullptr;
        swap(root->left, root->right);
        invertTree(root->left);
        invertTree(root->right);
        return root;
    }
};

// 方法2：BFS层序迭代翻转
class SolutionBfs
{
public:
    TreeNode *invertTree(TreeNode *root)
    {
        if (root == nullptr) return nullptr;
        queue<TreeNode*> q;
        q.push(root);
        while (!q.empty())
        {
            TreeNode *cur = q.front();
            q.pop();

            swap(cur->left, cur->right);
            if (cur->left)
                q.push(cur->left);
            if (cur->right)
                q.push(cur->right);
        }
        return root;
    }
};

// 前序遍历打印
void prePrint(TreeNode *root)
{
    if (!root) return;
    cout << root->val << " ";
    prePrint(root->left);
    prePrint(root->right);
}

// 释放内存
void freeTree(TreeNode *root)
{
    if (!root)
        return;
    freeTree(root->left);
    freeTree(root->right);
    delete root;
}

int main()
{
    // 构建测试树
    /*
         4
       /   \
      2     7
     / \   / \
    1  3  6  9
    */
    TreeNode *root = new TreeNode(4);
    root->left = new TreeNode(2);
    root->right = new TreeNode(7);
    root->left->left = new TreeNode(1);
    root->left->right = new TreeNode(3);
    root->right->left = new TreeNode(6);
    root->right->right = new TreeNode(9);

    cout << "原树前序：";
    prePrint(root);
    cout << endl;

    // 测试递归
    SolutionRec sol1;
    TreeNode *res1 = sol1.invertTree(root);
    cout << "递归翻转后：";
    prePrint(res1);
    cout << endl;

    // 重新建树再测 BFS
    TreeNode *root2 = new TreeNode(4);
    root2->left = new TreeNode(2);
    root2->right = new TreeNode(7);
    root2->left->left = new TreeNode(1);
    root2->left->right = new TreeNode(3);
    root2->right->left = new TreeNode(6);
    root2->right->right = new TreeNode(9);

    SolutionBfs sol2;
    TreeNode *res2 = sol2.invertTree(root2);
    cout << "BFS翻转后：";
    prePrint(res2);
    cout << endl;

    freeTree(res1);
    freeTree(res2);
    return 0;
}