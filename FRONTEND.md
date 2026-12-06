# Flight Reservation System — 前端说明

WinUI 3 + C++/WinRT，MVVM。界面全英文，只做必要的功能，不加装饰。

## 1. 结构

```
MainWindow            只有一个 Frame（RootFrame），所有页面在其中切换
*.xaml / *.idl        View：页面和两个公共控件，放在项目根目录（见第 5 节）
ViewModels.idl        所有 ViewModel 的 WinRT 声明 —— View 绑定的契约
ViewModels/           ViewModel 实现 + 公共设施
  BindableBase.h        INotifyPropertyChanged 的通用实现
  NavigationService     页面跳转（ViewModel 不直接引用 View）
  AppState.h            页面之间共享的预订流程状态（搜索条件、已选航班、完成页内容）
  UiHelpers             字符串 / 日期转换、错误处理、显示格式
```

- View 只做绑定（`x:Bind`），按钮通过 `Click="{x:Bind ViewModel.Method}"` 直接调用 ViewModel 方法。代码后置只处理
  搜索框弹出建议列表、首页促销弹窗、两个控制台之间的切换链接。
- ViewModel 通过 `AppHost::Get<XxxService>()` 调用后端，只捕获 `AppError` 并把英文消息显示在页面上。
- ViewModel 头文件中的属性访问器由 `ViewModels.idl` 机械生成：`Xxx(value)` 是界面双向绑定写回时调用的
  setter（不再通知，避免输入框光标跳动）；`SetXxx(value)` 是代码修改属性并通知界面。

## 2. 页面

| 页面 | 文件 | 说明 |
|---|---|---|
| 账户模块 | `AccountBar` | 每页顶部。未登录：Sign in / Register；顾客：My bookings / Customer service / Account / Log out；员工：Console / Account / Log out |
| 搜索模块 | `SearchPanel` | 页面一、二共用。单程/往返、出发地、目的地、日期、人数（1–5）、航司（可选）。点击出发地/目的地输入框时弹出城市列表（先 Popular，再按 A–Z 分组），输入时按代码/城市/机场名过滤；目的地只列出可从出发地直飞的城市 |
| 一 首页 | `HomePage` | 账户 + 搜索 + 本月优惠横幅；每月第一次打开程序时弹窗显示一次促销 |
| 二 航班列表 | `ResultsPage` | 账户 + 搜索 + 航班列表。第一行是排序（时间早/晚、价格低/高）；每行航班按舱位显示价格按钮，点击即选择。单程 → 确认页；往返 → 返程列表（只显示去程到达 1 小时后起飞的航班） |
| 三 确认 | `CheckoutPage` | 必须已登录（选好航班时若未登录先跳登录页，登录后自动回来）。航班模块、乘客模块（每位乘客一个，顶部可选常用乘客，选“New passenger”才显示填写栏，可勾选保存为常用）、付款模块（模拟，无地址）。信息不完整或卡号/有效期/CVV 不合法时不跳转，显示原因 |
| 四 完成 | `ConfirmationPage` | 感谢信息、确认号、座位、金额；Continue booking / View my bookings |
| 五 我的预约 | `MyBookingsPage` | 所有订单。可直接取消（两步确认，自动退款）；改签点 “Request a change”，系统自动给代理发送改签请求 |
| 六 登录/注册 | `LoginPage` | 所有角色共用；顾客 → 首页（或继续确认页），代理 → 代理控制台，管理员 → 管理员控制台。注册时本人乘客信息必填 |
| 七 账户 | `AccountPage` | 修改个人资料、修改密码、增删改常用乘客（本人不可删除，含本人最多 5 位） |
| 八 客服 | `SupportPage` | 给代理发文字留言，下方显示历史留言和代理回复 |
| 代理控制台 | `AgentPage` | Messages：回复顾客留言 / 改签请求；Bookings：按确认号或乘客姓名查订单，取消整单或单个乘客、改座、改签到同航线其他航班；Customers：查找、编辑、新建顾客；Schedules：某天的航班及上座情况、乘客名单、每周时刻表 |
| 管理员控制台 | `AdminPage` | Flights：新增 / 编辑 / 删除航班周期（有历史订单时改为停用），取消某一天的航班并退款；Airports, airlines and aircraft：机场、航司、机型（客舱布局每行一条，如 `Economy 4-30 ABC-DEF`）；Users：创建代理 / 管理员账号、改角色、启用 / 停用。也可进入代理控制台 |

## 3. 预订流程

```
首页/列表页 Search ─▶ ResultsPage(去程) ─┬─ 单程 ──────────────▶ ┐
                                       └─ 往返 ▶ ResultsPage(返程) ┤
                                    未登录 ◀─ LoginPage ◀───────────┤
                                                                ▼
                              CheckoutPage ──Confirm──▶ ConfirmationPage
```

往返会生成两个订单（两个确认号），用同一张卡分别付款；任何一步失败都会撤销本次已创建的订单并退回已扣款项。
付款失败后重试不会重复创建“新乘客”。

## 4. 演示

账号：`alice / alice123`（顾客）、`agent / agent123`、`admin / admin123`。
测试卡：`4111 1111 1111 1111` 成功，`4000 0000 0000 0002` 模拟拒付；有效期填 `12/29` 这类未来日期，CVV 任意 3 位。

## 5. 说明与已知限制

- **我无法在 Windows / Visual Studio 中编译。** 已做的验证：
  - 全部 ViewModel 和页面代码后置用一个 C++/WinRT 模拟层在 g++ 下编译通过（无警告）；
  - 用该模拟层驱动 ViewModel 跑了完整流程测试（95 项：搜索、往返选择、登录跳转、确认页校验、拒付重试、
    我的预约、客服、账户、代理和管理员的各项操作），并在 AddressSanitizer 下通过；
  - 用脚本把 XAML 中全部 257 个 `x:Bind` 与 `ViewModels.idl` 对照（成员存在、事件绑定无参方法、TwoWay 只绑可写属性、类型匹配）。

  XAML 编译器和 MIDL 只能在你的机器上跑，第一次生成时可能还会有零星报错，把错误信息发给我即可。
- 页面放在项目根目录而不是 `Views/` 文件夹：C++/WinRT 生成的 `X.g.h` 用文件名（不带路径）查找 XAML 编译器
  生成的 `X.xaml.g.h`，子文件夹中的页面容易找不到；在 Solution Explorer 里它们归在 **Views** 筛选器下。
- Service 在 UI 线程同步调用（本地 SQLite，足够快）。如果以后改成远程服务，在 ViewModel 中改为
  `co_await winrt::resume_background()` 即可，View 不用改。
- 窗口启动大小 1280×900；页面最大宽度 1150，窄窗口下部分横排控件可能需要横向滚动。
