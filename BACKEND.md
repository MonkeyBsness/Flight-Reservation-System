# Flight Reservation System — 后端说明

## 1. 分层结构

```
View (XAML)  ──绑定──▶  ViewModel (C++/WinRT, 前端实现)
                              │  AppHost::Get<XxxService>()
                              ▼
Services/        业务逻辑 + 权限检查 + 事务        ← ViewModel 只调用这一层
Repositories/    I*Repository 接口 + Sqlite/ 实现   ← 只做读写
Data/            DatabaseManager / Schema / 初始化与演示数据
Models/          实体类 + 枚举
Common/          AppHost（组合根）、ServiceContainer、日期时间、时钟、密码哈希、异常
```

`App::OnLaunched` 已调用 `AppHost::Initialize(...)`。数据库文件是
`%LOCALAPPDATA%\Packages\<包名>\LocalState\flights.db`，第一次启动自动建表并写入演示数据。
要重置数据，删除这个文件即可。

## 2. 数据库设计要点

| 表 | 说明 |
|---|---|
| `Airports` / `Airlines` | 机场存 IATA 代码（`YYZ`、`YTZ` 都属于 Toronto） |
| `Aircraft_Types` + `Cabin_Sections` | 机型与客舱布局，例：B738 = 1–3 排 Business `AC-DF` + 4–30 排 Economy `ABC-DEF` |
| `Flights` | **航班周期**：`WS001` 每个工作日（`days_of_week` 位掩码）12:00 YYZ→YVR，有效期 `valid_from`–`valid_to` |
| `Reserved_Flights` | 某一天的具体航班，**第一次被预订时才创建**（`UNIQUE(flight_id, departure_date)`） |
| `Customers` | 乘客，不一定是用户；`created_by` 记录是谁录入的（为他人订票时据此判断权限） |
| `Users` | `self_customer` 指向用户本人的 Customer |
| `User_Customer_Save` | 用户保存的常用乘客（含本人最多 5 位） |
| `Bookings` | 一次下单 = 一个确认号 + 一次付款 |
| `Reservations` | 每位乘客一条，存 `reserved_flight_id` + `seat_index` |
| `Payments` | 模拟支付记录，退款也是一条记录 |
| `Promotions` / `Promotion_Log` | 每月随机促销与“本月是否已展示” |
| `Support_Messages` | 顾客发给代理的留言及回复（含自动生成的改签请求） |

数据库版本号为 2（`PRAGMA user_version`）。v1 的旧数据库启动时会自动迁移（新增 `Customers.created_by` 列和 `Support_Messages` 表），不需要删库。

### 座位：为什么没有用 900 位的位图列

座位号已经存在每条 `Reservations.seat_index` 里（取消、改座时必须知道是谁坐哪个座位）。
如果再在 `Reserved_Flights` 里存一份位图，就有两份数据需要同步，任何一步漏改都会出现
“位图说有人、实际没人”。现在的做法：

- 占座由部分唯一索引保证：
  `UNIQUE(reserved_flight_id, seat_index) WHERE status IN (Held, Confirmed)`。
  两个人同时抢一个座位，数据库只会让一个成功，不可能超卖。
- 位图在需要时现算：`FlightService::GetSeatMap()` 返回的 `SeatMap::occupancy` 就是
  `std::vector<bool>`，下标 = 座位下标，和你设想的位图完全一样，界面直接用。
- 座位数由机型计算：`SeatLayoutService::TotalSeats / SeatCount / EnumerateSeats / IndexOf("12A") / Label(idx)`。
  单机最多 900 座（`kMaxSeats`）。

### 订单状态

```
Booking:      PendingPayment ──付款──▶ Confirmed ──取消──▶ Cancelled
                    │  └──取消──────────────────────────▶ Cancelled
                    └──15 分钟未付款──▶ Expired（座位自动释放）
Reservation:  Held ──▶ Confirmed ──▶ Cancelled；Held ──▶ Expired
```

## 3. 给 ViewModel 的接口

所有 Service 都在 `Services/Headers/`，DTO 在 `Services/Headers/Dto.h`。字符串都是 UTF-8 `std::string`，
日期 `int32_t yyyymmdd`，时刻是“距午夜分钟数”，金额是“分”。辅助函数：`DateUtil::Format`、
`TimeUtil::Format`、`TimeUtil::FormatDuration`、`FormatMoney`、`ToString(enum)`。

| Service | 主要方法 | 角色 |
|---|---|---|
| `AuthenticationService` | `Login` `Logout` `Register` `ChangePassword` `IsUsernameAvailable`；管理员：`CreateUser` `GetAllUsers` `SetUserRole` `SetUserActive` `ResetPassword` | 所有 |
| `UserSession` | `CurrentUser` `IsSignedIn` `IsStaff` `Subscribe(callback)`（登录状态变化时切换页面/菜单） | 所有 |
| `FlightService` | `SearchAirports(text)` `GetReachableDestinations(from)` `GetAirlines` `SearchFlights(criteria)` `GetFlightOffer` `GetSeatMap` `GetSchedules` `GetDepartures` | 所有（无需登录） |
| `CustomerService` | `GetMyProfile` `UpdateMyProfile` `GetBookablePassengers` `CanSaveMorePassengers` `AddPassenger(c, saveAsFrequent)` `AddSavedPassenger` `UpdateSavedPassenger` `RemoveSavedPassenger`；代理：`SearchCustomers` `CreateCustomer` `UpdateCustomer` `DeleteCustomer` | 登录后 |
| `BookingService` | `CreateBooking` `GetBooking` `GetBookingByCode` `GetMyBookings` `CancelBooking` `CancelReservation` `ChangeSeat` `ChangeFlight`；代理：`SearchBookings` `GetBookingsForCustomer` `GetPassengerManifest` | 登录后 |
| `PaymentService` | `PayBooking` `GetPayments` `ValidateRequest`（只校验不扣款）；静态 `IsLuhnValid` `CardBrand` | 登录后 |
| `FlightManagementService` | 机场 / 航司 / 机型 / 航班周期的增删改，`CancelFlightOnDate` | 管理员 |
| `PromotionService` | `GetPromotionToShow`（启动时调用，本月只返回一次）`GetCurrentPromotion`；管理员增删改 | 所有 |
| `SupportService` | `SubmitMessage` `RequestBookingChange` `GetMyMessages`；代理：`GetMessages` `Reply` | 登录后 |

### 搜索页流程

1. 始发地 `AutoSuggestBox.TextChanged` → `FlightService::SearchAirports(text)`（按代码/城市/机场名匹配）。
2. 选中始发地 → `GetReachableDestinations(code)` 填充目的地下拉框（只含能直飞到达的机场）。
3. 填日期、人数（必填，1–5 人），航司、时间段、舱位（可选）→ `SearchFlights(criteria)` 得到 `FlightOffer` 列表，
   每个 offer 带各舱位的剩余座位和票价。
4. 选航班 → `GetSeatMap(flightId, date)` 画座位图（`rows[i].layout` 中的 `-` 是过道，`SeatInfo::column` 是列位置）。
5. `CustomerService::GetBookablePassengers()` 选乘客 → `BookingService::CreateBooking(request)`
   （座位可指定也可留空自动分配，同一排相邻优先）→ 得到 `PendingPayment` 订单与确认号。
6. `PaymentService::PayBooking(bookingId, card)` → `Confirmed`。

### 错误处理

Service 只抛 `AppError` 的子类（`Common/Errors.h`）：`ValidationError`、`NotFoundError`、`ConflictError`、
`UnauthorizedError`、`ForbiddenError`、`PaymentDeclinedError`。`what()` 是可以直接显示给用户的英文提示。

### 线程

Service 是线程安全的（内部用数据库锁和事务），可以并且**应该**在后台线程调用，避免卡 UI：

```cpp
winrt::fire_and_forget FlightSearchViewModel::SearchAsync()
{
    auto strong = get_strong();
    auto ui = winrt::Microsoft::UI::Dispatching::DispatcherQueue::GetForCurrentThread();

    FlightSearchCriteria c;
    c.fromAirport = winrt::to_string(m_from);
    c.toAirport   = winrt::to_string(m_to);
    c.date        = m_date;          // yyyymmdd
    c.passengers  = m_passengers;

    co_await winrt::resume_background();
    std::vector<FlightOffer> offers;
    std::string error;
    try { offers = AppHost::Get<FlightService>()->SearchFlights(c); }
    catch (AppError const& e) { error = e.what(); }

    co_await wil::resume_foreground(ui);
    m_results.Clear();
    for (auto const& o : offers) m_results.Append(winrt::make<FlightOfferItemViewModel>(o));
    ErrorMessage(winrt::to_hstring(error));
}
```

`UserSession::Subscribe` 的回调在调用 `Login/Logout` 的线程上执行，更新 UI 前同样要切回 UI 线程。

> 目前的前端为了简单，直接在 UI 线程同步调用 Service（本地 SQLite，响应在毫秒级；登录时的密码哈希在 Debug 版可能有零点几秒）。见 `FRONTEND.md`。

## 4. 演示数据

| 账号 | 密码 | 角色 |
|---|---|---|
| `admin` | `admin123` | 管理员 |
| `agent` | `agent123` | 航班代理 |
| `alice` | `alice123` | 顾客（已保存常用乘客 Bob Smith） |

- 23 条航班周期，含 `WS001` 工作日 12:00 YYZ→YVR、Porter 从 YTZ 起飞的航班、跨日到达的 `AC851` YYC→LHR。
- 测试卡号：`4111 1111 1111 1111`（成功）、`5555 5555 5555 4444`（成功）、`4000 0000 0000 0002`（模拟拒付）。
  有效期填未来任意月份，CVV 任意 3 位数字。

## 5. 测试

`Flight Reservation System/tests/BackendTests.cpp` 是不依赖 WinUI 的场景测试（132 项检查：搜索、下单、支付、
拒付、锁座超时、改座、改签、退款、权限、管理员操作、每月促销、客服留言、16 线程并发抢座、数据持久化、v1→v2 迁移）。
它不在 `.vcxproj` 里。在 WSL / Linux / macOS 中运行：

```bash
cd "Flight Reservation System"
bash tests/build.sh
```

## 6. 已知简化

- 时区：机场存标准时间 UTC 偏移，用于计算到达时间，不处理夏令时；“是否已起飞”用本机时间判断。
- 改签后的差价直接从原卡模拟扣款或退款。
- 每月促销目前只做通知；`IPricingPolicy` 留好了接口，以后可以加促销折扣。
