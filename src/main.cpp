#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <graphics.h>
#include <conio.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

const int kScreenWidth = 1280;
const int kScreenHeight = 720;
const int kNodeRadius = 30;

enum class NodeState
{
    Hidden,
    Normal,
    Selected,
    Merged,
    Finished
};

struct HuffmanNode
{
    char ch = '\0';
    int weight = 0;
    HuffmanNode* left = nullptr;
    HuffmanNode* right = nullptr;
    bool isLeaf = false;

    float currentX = 0.0f;
    float currentY = 0.0f;
    float naturalX = 0.0f;
    float naturalY = 0.0f;
    float standardX = 0.0f;
    float standardY = 0.0f;

    NodeState state = NodeState::Hidden;
    std::string code;
    int id = 0;
};

struct MergeStep
{
    HuffmanNode* first = nullptr;
    HuffmanNode* second = nullptr;
    HuffmanNode* parent = nullptr;
};

struct BuildResult
{
    std::vector<std::unique_ptr<HuffmanNode>> allNodes;
    std::vector<HuffmanNode*> leaves;
    std::vector<MergeStep> steps;
    HuffmanNode* root = nullptr;
};

struct NodePosition
{
    HuffmanNode* node = nullptr;
    float startX = 0.0f;
    float startY = 0.0f;
    float targetX = 0.0f;
    float targetY = 0.0f;
};

float lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}

float smoothStep(float t)
{
    t = std::max(0.0f, std::min(1.0f, t));
    return t * t * (3.0f - 2.0f * t);
}

std::wstring toWide(const std::string& text)
{
    return std::wstring(text.begin(), text.end());
}

std::wstring makeNodeText(const HuffmanNode* node)
{
    if (node->isLeaf)
    {
        std::wstring text;
        text += static_cast<wchar_t>(node->ch);
        text += L"\n";
        text += std::to_wstring(node->weight);
        return text;
    }
    return std::to_wstring(node->weight);
}

void drawCenteredText(int left, int top, int right, int bottom, const std::wstring& text, int fontSize, COLORREF color)
{
    setbkmode(TRANSPARENT);
    settextcolor(color);
    settextstyle(fontSize, 0, L"Consolas");
    RECT rect{ left, top, right, bottom };
    drawtext(text.c_str(), &rect, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
}

void drawLabel(int x, int y, const std::wstring& text, int fontSize, COLORREF color)
{
    setbkmode(TRANSPARENT);
    settextcolor(color);
    settextstyle(fontSize, 0, L"Consolas");
    outtextxy(x, y, text.c_str());
}

HuffmanNode* createLeaf(
    std::vector<std::unique_ptr<HuffmanNode>>& allNodes,
    char ch,
    int weight,
    int id)
{
    std::unique_ptr<HuffmanNode> node = std::make_unique<HuffmanNode>();
    node->ch = ch;
    node->weight = weight;
    node->isLeaf = true;
    node->state = NodeState::Normal;
    node->id = id;

    HuffmanNode* raw = node.get();
    allNodes.push_back(std::move(node));
    return raw;
}

HuffmanNode* createParent(
    std::vector<std::unique_ptr<HuffmanNode>>& allNodes,
    HuffmanNode* left,
    HuffmanNode* right,
    int id)
{
    std::unique_ptr<HuffmanNode> node = std::make_unique<HuffmanNode>();
    node->weight = left->weight + right->weight;
    node->left = left;
    node->right = right;
    node->isLeaf = false;
    node->state = NodeState::Hidden;
    node->id = id;

    HuffmanNode* raw = node.get();
    allNodes.push_back(std::move(node));
    return raw;
}

BuildResult buildHuffmanTree()
{
    BuildResult result;
    const std::vector<std::pair<char, int>> data{
        {'A', 5},
        {'B', 9},
        {'C', 12},
        {'D', 13},
        {'E', 16},
        {'F', 45}
    };

    std::vector<HuffmanNode*> candidates;
    int nextId = 0;

    for (const auto& item : data)
    {
        HuffmanNode* leaf = createLeaf(result.allNodes, item.first, item.second, nextId++);
        result.leaves.push_back(leaf);
        candidates.push_back(leaf);
    }

    while (candidates.size() > 1)
    {
        std::sort(candidates.begin(), candidates.end(), [](const HuffmanNode* a, const HuffmanNode* b) {
            if (a->weight != b->weight)
            {
                return a->weight < b->weight;
            }
            return a->id < b->id;
        });

        HuffmanNode* first = candidates[0];
        HuffmanNode* second = candidates[1];
        HuffmanNode* parent = createParent(result.allNodes, first, second, nextId++);

        result.steps.push_back(MergeStep{ first, second, parent });
        candidates.erase(candidates.begin(), candidates.begin() + 2);
        candidates.push_back(parent);
    }

    result.root = candidates.empty() ? nullptr : candidates[0];
    return result;
}

int countLeaves(HuffmanNode* node)
{
    if (node == nullptr)
    {
        return 0;
    }
    if (node->isLeaf)
    {
        return 1;
    }
    return countLeaves(node->left) + countLeaves(node->right);
}

void assignStandardLayout(HuffmanNode* node, int depth, int& leafIndex, int totalLeaves)
{
    if (node == nullptr)
    {
        return;
    }

    const float leftMargin = 150.0f;
    const float rightMargin = 150.0f;
    const float usableWidth = static_cast<float>(kScreenWidth) - leftMargin - rightMargin;
    const float leafGap = totalLeaves <= 1 ? 0.0f : usableWidth / static_cast<float>(totalLeaves - 1);

    if (node->isLeaf)
    {
        node->standardX = leftMargin + leafGap * static_cast<float>(leafIndex);
        node->standardY = 110.0f + depth * 92.0f;
        ++leafIndex;
        return;
    }

    assignStandardLayout(node->left, depth + 1, leafIndex, totalLeaves);
    assignStandardLayout(node->right, depth + 1, leafIndex, totalLeaves);

    node->standardX = (node->left->standardX + node->right->standardX) * 0.5f;
    node->standardY = 110.0f + depth * 92.0f;
}

void assignNaturalLayout(HuffmanNode* node, int depth)
{
    if (node == nullptr)
    {
        return;
    }

    node->naturalX = node->standardX;
    node->naturalY = 555.0f - depth * 82.0f;

    assignNaturalLayout(node->left, depth + 1);
    assignNaturalLayout(node->right, depth + 1);
}

void assignCodes(HuffmanNode* node, const std::string& prefix)
{
    if (node == nullptr)
    {
        return;
    }

    node->code = prefix;
    if (node->isLeaf && node->code.empty())
    {
        node->code = "0";
    }

    assignCodes(node->left, prefix + "0");
    assignCodes(node->right, prefix + "1");
}

void prepareLayout(BuildResult& result)
{
    const int totalLeaves = countLeaves(result.root);
    int leafIndex = 0;
    assignStandardLayout(result.root, 0, leafIndex, totalLeaves);
    assignNaturalLayout(result.root, 0);
    assignCodes(result.root, "");

    const float startY = 650.0f;
    const float startLeft = 170.0f;
    const float gap = 170.0f;

    for (size_t i = 0; i < result.leaves.size(); ++i)
    {
        result.leaves[i]->currentX = startLeft + gap * static_cast<float>(i);
        result.leaves[i]->currentY = startY;
        result.leaves[i]->state = NodeState::Normal;
    }

    for (const auto& node : result.allNodes)
    {
        if (!node->isLeaf)
        {
            node->currentX = node->naturalX;
            node->currentY = node->naturalY;
            node->state = NodeState::Hidden;
        }
    }
}

bool isVisible(const HuffmanNode* node)
{
    return node != nullptr && node->state != NodeState::Hidden;
}

void drawBackground()
{
    setbkcolor(RGB(255, 240, 246));
    cleardevice();

    setfillcolor(RGB(255, 231, 240));
    solidrectangle(0, 0, kScreenWidth, 170);

    setfillcolor(RGB(255, 247, 249));
    solidrectangle(0, 170, kScreenWidth, kScreenHeight);

    setlinecolor(RGB(221, 180, 193));
    for (int y = 600; y <= 670; y += 18)
    {
        line(0, y, kScreenWidth, y - 18);
    }
}

void drawBranch(const HuffmanNode* parent, const HuffmanNode* child)
{
    if (!isVisible(parent) || !isVisible(child))
    {
        return;
    }

    setlinecolor(RGB(128, 83, 50));
    setlinestyle(PS_SOLID, 5);
    line(
        static_cast<int>(parent->currentX),
        static_cast<int>(parent->currentY),
        static_cast<int>(child->currentX),
        static_cast<int>(child->currentY));
    setlinestyle(PS_SOLID, 1);
}

void drawBitLabel(const HuffmanNode* parent, const HuffmanNode* child, const wchar_t* bit)
{
    if (!isVisible(parent) || !isVisible(child))
    {
        return;
    }

    const int x = static_cast<int>((parent->currentX + child->currentX) * 0.5f);
    const int y = static_cast<int>((parent->currentY + child->currentY) * 0.5f);

    setfillcolor(RGB(255, 255, 245));
    setlinecolor(RGB(120, 95, 70));
    solidcircle(x, y, 13);
    circle(x, y, 13);
    drawCenteredText(x - 12, y - 12, x + 12, y + 12, bit, 18, RGB(80, 60, 45));
}

void drawFlowerNode(const HuffmanNode* node)
{
    if (!isVisible(node))
    {
        return;
    }

    const int x = static_cast<int>(node->currentX);
    const int y = static_cast<int>(node->currentY);

    COLORREF petalColor = RGB(255, 164, 193);
    COLORREF centerColor = RGB(255, 236, 244);
    COLORREF outlineColor = RGB(190, 94, 126);

    if (node->state == NodeState::Selected)
    {
        outlineColor = RGB(232, 172, 28);
        petalColor = RGB(255, 190, 209);
    }
    else if (node->state == NodeState::Merged)
    {
        outlineColor = RGB(211, 80, 120);
        petalColor = RGB(255, 145, 184);
    }

    setfillcolor(petalColor);
    setlinecolor(outlineColor);
    solidellipse(x - 13, y - 38, x + 13, y - 10);
    solidellipse(x + 10, y - 20, x + 40, y + 7);
    solidellipse(x + 5, y + 8, x + 29, y + 39);
    solidellipse(x - 29, y + 8, x - 5, y + 39);
    solidellipse(x - 40, y - 20, x - 10, y + 7);

    setfillcolor(centerColor);
    solidcircle(x, y, kNodeRadius);
    setlinecolor(outlineColor);
    circle(x, y, kNodeRadius);

    if (node->state == NodeState::Selected)
    {
        setlinecolor(RGB(242, 184, 36));
        circle(x, y, kNodeRadius + 5);
        circle(x, y, kNodeRadius + 8);
    }

    drawCenteredText(x - 28, y - 26, x + 28, y + 28, makeNodeText(node), 17, RGB(70, 40, 55));
}

void drawParentNode(const HuffmanNode* node)
{
    if (!isVisible(node))
    {
        return;
    }

    const int x = static_cast<int>(node->currentX);
    const int y = static_cast<int>(node->currentY);

    COLORREF fillColor = RGB(255, 215, 229);
    COLORREF outlineColor = RGB(174, 92, 122);

    if (node->state == NodeState::Merged)
    {
        fillColor = RGB(255, 188, 211);
        outlineColor = RGB(210, 78, 118);
    }
    else if (node->state == NodeState::Selected)
    {
        outlineColor = RGB(232, 172, 28);
    }

    setfillcolor(fillColor);
    setlinecolor(outlineColor);
    solidcircle(x, y, kNodeRadius);
    circle(x, y, kNodeRadius);

    if (node->state == NodeState::Selected || node->state == NodeState::Merged)
    {
        setlinecolor(node->state == NodeState::Selected ? RGB(242, 184, 36) : RGB(210, 78, 118));
        circle(x, y, kNodeRadius + 5);
    }

    drawCenteredText(x - 28, y - 20, x + 28, y + 20, makeNodeText(node), 18, RGB(75, 45, 55));
}

void drawCodeLabel(const HuffmanNode* node)
{
    if (!isVisible(node) || !node->isLeaf)
    {
        return;
    }

    std::string text;
    text += node->ch;
    text += ": ";
    text += node->code;

    drawLabel(
        static_cast<int>(node->currentX + 34),
        static_cast<int>(node->currentY + 18),
        toWide(text),
        16,
        RGB(86, 58, 72));
}

void drawMergeHistory(const std::vector<MergeStep>& steps)
{
    drawLabel(980, 95, L"Merge Steps", 20, RGB(92, 55, 70));
    for (size_t i = 0; i < steps.size(); ++i)
    {
        const MergeStep& step = steps[i];
        std::wstringstream line;
        line << i + 1 << L". " << step.first->weight << L" + " << step.second->weight
             << L" = " << step.parent->weight;
        drawLabel(980, 125 + static_cast<int>(i) * 27, line.str(), 16, RGB(104, 72, 82));
    }
}

void renderScene(
    const std::vector<std::unique_ptr<HuffmanNode>>& allNodes,
    const std::vector<MergeStep>& steps,
    const std::wstring& title,
    bool showBitLabels,
    bool showCodes)
{
    drawBackground();
    drawCenteredText(0, 18, kScreenWidth, 62, L"樱花树下的哈夫曼树生成与可视化", 30, RGB(117, 60, 82));
    drawCenteredText(0, 58, kScreenWidth, 90, title, 18, RGB(128, 84, 98));

    for (const auto& node : allNodes)
    {
        drawBranch(node.get(), node->left);
        drawBranch(node.get(), node->right);
    }

    if (showBitLabels)
    {
        for (const auto& node : allNodes)
        {
            drawBitLabel(node.get(), node->left, L"0");
            drawBitLabel(node.get(), node->right, L"1");
        }
    }

    for (const auto& node : allNodes)
    {
        if (node->isLeaf)
        {
            drawFlowerNode(node.get());
        }
        else
        {
            drawParentNode(node.get());
        }
    }

    if (showCodes)
    {
        for (const auto& node : allNodes)
        {
            drawCodeLabel(node.get());
        }
        drawMergeHistory(steps);
    }

    drawLabel(32, 675, L"Press any key to exit after the animation.", 16, RGB(118, 77, 90));
    FlushBatchDraw();
}

void pauseScene(
    const std::vector<std::unique_ptr<HuffmanNode>>& allNodes,
    const std::vector<MergeStep>& steps,
    const std::wstring& title,
    int milliseconds,
    bool showBitLabels = false,
    bool showCodes = false)
{
    const int frames = std::max(1, milliseconds / 16);
    for (int i = 0; i < frames; ++i)
    {
        renderScene(allNodes, steps, title, showBitLabels, showCodes);
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}

bool hasExitInput()
{
    if (_kbhit())
    {
        _getch();
        return true;
    }

    ExMessage message{};
    while (peekmessage(&message, EX_KEY | EX_MOUSE))
    {
        if (message.message == WM_KEYDOWN || message.message == WM_LBUTTONDOWN || message.message == WM_CLOSE)
        {
            return true;
        }
    }

    return false;
}

void clearPendingInput()
{
    ExMessage message{};
    while (peekmessage(&message, EX_KEY | EX_MOUSE | EX_WINDOW))
    {
    }
}

void waitForExit(
    const std::vector<std::unique_ptr<HuffmanNode>>& allNodes,
    const std::vector<MergeStep>& steps)
{
    clearPendingInput();
    while (!hasExitInput())
    {
        renderScene(allNodes, steps, L"Standard Huffman tree view with 0/1 edges and leaf codes", true, true);
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}

void collectSubtreePositions(HuffmanNode* node, std::vector<NodePosition>& positions)
{
    if (node == nullptr || !isVisible(node))
    {
        return;
    }

    positions.push_back(NodePosition{
        node,
        node->currentX,
        node->currentY,
        node->naturalX,
        node->naturalY
    });

    collectSubtreePositions(node->left, positions);
    collectSubtreePositions(node->right, positions);
}

void animatePositions(
    const std::vector<std::unique_ptr<HuffmanNode>>& allNodes,
    const std::vector<MergeStep>& steps,
    std::vector<NodePosition>& positions,
    const std::wstring& title,
    int milliseconds)
{
    const int frames = std::max(1, milliseconds / 16);
    for (int frame = 0; frame <= frames; ++frame)
    {
        const float t = smoothStep(static_cast<float>(frame) / static_cast<float>(frames));
        for (const NodePosition& item : positions)
        {
            item.node->currentX = lerp(item.startX, item.targetX, t);
            item.node->currentY = lerp(item.startY, item.targetY, t);
        }

        renderScene(allNodes, steps, title, false, false);
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}

void animateMergeStep(
    const std::vector<std::unique_ptr<HuffmanNode>>& allNodes,
    const std::vector<MergeStep>& steps,
    const MergeStep& step,
    int index)
{
    std::wstringstream selectTitle;
    selectTitle << L"Step " << index + 1 << L": select two minimum nodes "
                << step.first->weight << L" and " << step.second->weight;

    step.first->state = NodeState::Selected;
    step.second->state = NodeState::Selected;
    pauseScene(allNodes, steps, selectTitle.str(), 650);

    std::vector<NodePosition> movingNodes;
    collectSubtreePositions(step.first, movingNodes);
    collectSubtreePositions(step.second, movingNodes);
    animatePositions(allNodes, steps, movingNodes, L"Selected nodes move to their natural tree positions", 850);

    step.parent->currentX = step.parent->naturalX;
    step.parent->currentY = step.parent->naturalY;
    step.parent->state = NodeState::Merged;

    std::wstringstream mergeTitle;
    mergeTitle << L"Create parent node: " << step.first->weight << L" + "
               << step.second->weight << L" = " << step.parent->weight;
    pauseScene(allNodes, steps, mergeTitle.str(), 850);

    step.first->state = NodeState::Finished;
    step.second->state = NodeState::Finished;
    step.parent->state = NodeState::Normal;
    pauseScene(allNodes, steps, L"Put the new parent node back into the candidate set", 450);
}

void animateRotation(
    const std::vector<std::unique_ptr<HuffmanNode>>& allNodes,
    const std::vector<MergeStep>& steps)
{
    std::vector<NodePosition> positions;
    for (const auto& node : allNodes)
    {
        node->state = NodeState::Finished;
        positions.push_back(NodePosition{
            node.get(),
            node->currentX,
            node->currentY,
            node->standardX,
            node->standardY
        });
    }

    const int frames = 150;
    for (int frame = 0; frame <= frames; ++frame)
    {
        const float t = smoothStep(static_cast<float>(frame) / static_cast<float>(frames));
        for (const NodePosition& item : positions)
        {
            item.node->currentX = lerp(item.startX, item.targetX, t);
            item.node->currentY = lerp(item.startY, item.targetY, t);
        }

        renderScene(allNodes, steps, L"View rotation: natural cherry tree -> standard Huffman tree", false, false);
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}

void playAnimation(BuildResult& result)
{
    pauseScene(result.allNodes, result.steps, L"Initial flower buds: each blossom is one weighted character", 1200);

    for (size_t i = 0; i < result.steps.size(); ++i)
    {
        animateMergeStep(result.allNodes, result.steps, result.steps[i], static_cast<int>(i));
    }

    if (result.root != nullptr)
    {
        result.root->state = NodeState::Finished;
    }

    pauseScene(result.allNodes, result.steps, L"The cherry Huffman tree has grown in its natural view", 2000);
    animateRotation(result.allNodes, result.steps);
    waitForExit(result.allNodes, result.steps);
}

int main()
{
    BuildResult result = buildHuffmanTree();
    prepareLayout(result);

    initgraph(kScreenWidth, kScreenHeight);
    BeginBatchDraw();
    setbkmode(TRANSPARENT);

    playAnimation(result);

    EndBatchDraw();
    closegraph();
    return 0;
}
