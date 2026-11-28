# 项目概览

## 目标与来源

用户在 2026-11-20 明确了学习方向：C++20、STL 底层练习、设计方法和进阶成熟的编程技巧；要求以 `.cursor/rules/karpathy-guidelines.mdc` 为规则参考，改进 `AGENTS.md` 并初始化知识库。

学习产出应包含能解释的实现与可核实的验证。练习具体做什么、实现哪些接口，按当次题目确定；候选方向见[练习指南](practice-guide.md)。

## 当前结构

```text
仓库根目录/
├── AGENTS.md                         # 项目协作与 C++20 练习规则
├── README.md                         # 项目入口
├── .cursor/rules/karpathy-guidelines.mdc  # 用户指定的行为准则
├── .agents/skills/                    # 已有本地技能
├── vector/                           # 首个 STL 练习
└── docs/
    ├── INDEX.md                      # 知识库索引
    ├── project-overview.md           # 稳定事实与结构
    ├── practice-guide.md             # 练习方法与候选主题
    ├── decisions.md                  # 重要决策及理由
    └── progress.md                   # 当前进度、问题与验证
```

`.agents/skills/` 内已有知识库初始化与更新、代码分析、重构、OpenSpec 等技能。技能文件的存在不代表对应代码、工作流产物或功能已经建立。

## 实现与接口现状

- 初始化前，目录内仅发现 `AGENTS.md`、Karpathy 规则及本地技能文件；没有 C++ 源码、README、构建配置、测试或既有项目知识库。
- [手写 vector](../vector/README.md) 的实现位于 [myvector.hpp](../vector/myvector.hpp)，提供 `scpp::myvector<T>`。目前支持访问和遍历、预留与自动扩容、拷贝与移动、尾部增删、清空和单元素删除。
- 实现使用默认分配器和三指针布局，分别维护存储起点、活对象区间终点和容量终点。扩容时，带自定义清理函数的 `std::unique_ptr` 暂管新存储，记录已构造的对象并在异常时回收。成功提交时，`release()` 返回缓冲区地址并清空守卫中的指针，之后由容器负责清理。尾插扩容先构造新尾元素，以支持参数引用容器内部元素。
- 练习按 C++20 的接口契约和本机 MSVC STL 的增长策略实现已有子集。自定义分配器传播、`constexpr` 和 `vector<bool>` 特化留作后续主题。
- 本地 Git 仓库使用 `main` 分支，远程 `origin` 指向 GitHub 上的 `Syagao/scpp`。
- 本次新增文档组织，不预设源码目录、构建系统、测试框架或标准库复刻范围；相关选择见[决策记录](decisions.md)。

以上初始化观察来自本地文件清单、相关文件内容和 Git 命令输出。工具链检查与后续变化统一记录在[进度与问题](progress.md)。
