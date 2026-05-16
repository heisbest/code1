#include <iostream>  
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <string_view>

struct UniqueNode
{
  int data;
  std::unique_ptr<UniqueNode> left;
  std::unique_ptr<UniqueNode> right;

  explicit UniqueNode(int val)
      : data(val), left(nullptr), right(nullptr) {}
};

struct SharedNode
{
  int data;
  std::shared_ptr<SharedNode> left;
  std::shared_ptr<SharedNode> right;

  explicit SharedNode(int val)
      : data(val), left(nullptr), right(nullptr) {}
};

template <typename NodePtr, typename MakeNode>
NodePtr BuildTree(int depth, MakeNode make_node)
{
  if (depth <= 0) {
    return nullptr;
  }

  NodePtr root = make_node(depth);
  root->left = BuildTree<NodePtr>(depth - 1, make_node);
  root->right = BuildTree<NodePtr>(depth - 1, make_node);
  return root;
}

std::unique_ptr<UniqueNode> BuildUniqueTree(int depth)
{
  return BuildTree<std::unique_ptr<UniqueNode>>(
      depth, [](int value) { return std::make_unique<UniqueNode>(value); });
}

std::shared_ptr<SharedNode> BuildSharedTree(int depth)
{
  return BuildTree<std::shared_ptr<SharedNode>>(
      depth, [](int value) { return std::make_shared<SharedNode>(value); });
}

class Timer
{
public:
  explicit Timer(std::string_view label = "Elapsed")
      : label_(label), start_(std::chrono::high_resolution_clock::now()) {}

  ~Timer()
  {
    const auto end = std::chrono::high_resolution_clock::now();
    const auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start_);
    std::cout << label_ << ": " << duration.count() << " ms\n";
  }

private:
  std::string_view label_;
  std::chrono::high_resolution_clock::time_point start_;
};

int ParseDepth(int argc, char *argv[])
{
  constexpr int kDefaultDepth = 20;
  constexpr int kMinDepth = 1;
  constexpr int kMaxDepth = 26;

  if (argc < 2) {
    return kDefaultDepth;
  }

  try {
    const int value = std::stoi(argv[1]);
    return std::clamp(value, kMinDepth, kMaxDepth);
  } catch (const std::exception &) {
    std::cerr << "Warning: invalid depth argument, using default " << kDefaultDepth << "\n";
    return kDefaultDepth;
  }
}

template <typename Builder>
void MeasureTree(const char *label, Builder builder, int depth)
{
  const auto start = std::chrono::high_resolution_clock::now();
  auto root = builder(depth);
  const auto built = std::chrono::high_resolution_clock::now();

  root.reset();
  const auto destroyed = std::chrono::high_resolution_clock::now();

  const auto duration_build = std::chrono::duration_cast<std::chrono::milliseconds>(built - start);
  const auto duration_destroy = std::chrono::duration_cast<std::chrono::milliseconds>(destroyed - built);

  std::cout << label << " construct: " << duration_build.count() << " ms\n";
  std::cout << label << " destroy  : " << duration_destroy.count() << " ms\n";
}

void Test(int depth)
{
  std::cout << "=== smart pointer test ===\n\n";
  Timer test_timer("Total test");

  std::cout << "--- test begin ---\n\n";
  MeasureTree("[unique_ptr]", BuildUniqueTree, depth);
  std::cout << "------------------------------------------\n";
  MeasureTree("[shared_ptr]", BuildSharedTree, depth);
}

int main(int argc, char *argv[])
{
  const int depth = ParseDepth(argc, argv);
  Test(depth);
  return 0;
}


