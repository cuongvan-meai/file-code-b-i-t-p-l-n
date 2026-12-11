/*
 * DE TAI 14 - QUAN LY VA XU LY DON HANG     // cường vào sửa 
 */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ID 16// chuỗi tối đa 15 ký tự + '\0'
#define MAX_CUSTOMER_ID 80
#define MAX_TIME 16

typedef enum {// trạng thái đơn 
    STATUS_PENDING,// đang chờ xử lý
    STATUS_PROCESSED,// đã xử lý
    STATUS_CANCELED// đã hủy
} TrangThaiDon;

typedef struct {
    char id[MAX_ID];// chuỗi tối đa 15 ký tự + '\0'
    char customer_id[MAX_CUSTOMER_ID];// chuỗi tối đa 79 ký tự + '\0'
    char placed_at[MAX_TIME];// chuỗi tối đa 15 ký tự + '\0'
    long long total;// số nguyên 64-bit (tiền lớn)
    TrangThaiDon status;// trạng thái đơn
} DonHang;

/* 1. Linked List: moi nut giu mot don hang va nut tiep theo. */
typedef struct NutDonHang NutDonHang;// khai báo trước
struct NutDonHang {// mỗi nút giữ một đơn hàng
    DonHang order;// dữ liệu
    NutDonHang *next;// con trỏ tới nút tiếp theo
};

/* 2. Queue: cac nut nay tro toi don hang trong Linked List. */
typedef struct NutHangDoi NutHangDoi;// khai báo trước
struct NutHangDoi {// mỗi nút trỏ tới một đơn hàng trong Linked List
    NutDonHang *order_node;// con trỏ tới nút đơn hàng trong Linked List
    NutHangDoi *next;// con trỏ tới nút tiếp theo trong Queue
};

/* 3. Stack: dinh Stack luon la don bi huy gan nhat. */
typedef struct NutNganXep NutNganXep;// khai báo trước
struct NutNganXep {// mỗi nút trỏ tới một đơn hàng trong Linked List
    NutDonHang *order_node;
    NutNganXep *next;
};

typedef struct {// hệ thống quản lý đơn hàng
    NutDonHang *orders;// danh sách liên kết các đơn hàng
    NutHangDoi *queue_front;// con trỏ tới nút đầu tiên trong Queue
    NutHangDoi *queue_rear;// con trỏ tới nút cuối cùng trong Queue
    NutNganXep *canceled_top;// con trỏ tới nút trên cùng trong Stack
    int next_order_number;// số thứ tự tiếp theo để tạo mã đơn hàng mới
} HeThongDonHang;

static const char *tenTrangThai(TrangThaiDon status) {// trả về chuỗi mô tả trạng thái đơn
    switch (status) {
        case STATUS_PENDING: return "CHO_XU_LY";// đang chờ xử lý
        case STATUS_PROCESSED: return "DA_XU_LY";
        case STATUS_CANCELED: return "DA_HUY";
        default: return "KHONG_RO";
    }
}

static void catXuongDong(char *text) {// cắt bỏ ký tự xuống dòng ở cuối chuỗi
    size_t length = strcspn(text, "\r\n");// tìm vị trí ký tự xuống dòng đầu tiên
    text[length] = '\0';// thay thế ký tự xuống dòng bằng ký tự kết thúc chuỗi
}

static int docMotDong(const char *prompt, char *buffer, size_t size) {// đọc một dòng từ stdin, bỏ ký tự xuống dòng, loại bỏ khoảng trắng ở đầu và cuối chuỗi
    for (;;) {// vòng lặp để hỏi lại nếu dữ liệu không hợp lệ
        printf("%s", prompt);// in ra lời nhắc
        if (fgets(buffer, (int)size, stdin) == NULL) return 0;// hết dữ liệu
        if (strchr(buffer, '\n') == NULL) {// nếu không có ký tự xuống dòng, nghĩa là dữ liệu quá dài
            fprintf(stderr, "Du lieu qua dai. Hay nhap lai.\n");// in ra thông báo lỗi
            int ch = getchar(); // nhìn ký tự kế tiếp
            if (ch != '\n' && ch != EOF) {// vẫn còn chữ thừa
                while ((ch = getchar()) != '\n' && ch != EOF) {}// đọc bỏ hết phần thừa
                puts("Du lieu qua dai. Hay nhap lai.");
                continue;// quay lại hỏi từ đầu
            }
        }
        catXuongDong(buffer);
        char *start = buffer + strspn(buffer, " \t");// bỏ qua space/tab ở đầu
        size_t len = strlen(start);
        while (len && (start[len - 1] == ' ' || start[len - 1] == '\t')) --len; // lùi len để bỏ ở cuối
        memmove(buffer, start, len);// dời chuỗi về đầu buffer
        buffer[len] = '\0';
        return 1;
    }
}
static int docChuoiKhongRong(const char *prompt, char *buffer, size_t size) {// đọc một chuỗi không rỗng từ stdin, bỏ ký tự xuống dòng, loại bỏ khoảng trắng ở đầu và cuối chuỗi
    do {
        if (!docMotDong(prompt, buffer, size)) return 0;// hết dữ liệu
        if (strcmp(buffer, "b") == 0 || strcmp(buffer, "B") == 0) {// người dùng muốn quay lại menu trước
            return 0;// trả về 0 để báo hủy thao tác
        }
        if (buffer[0] == '\0') {// rỗng thì hỏi lại
            printf("Du lieu khong duoc de trong. Hay nhap lai.\n");
        }
    } while (buffer[0] == '\0');// nếu không rỗng thì trả về 1 để báo có dữ liệu hợp lệ
    return 1;// có dữ liệu hợp lệ
}

static int docSoNguyen(const char *prompt, int minimum, int maximum) {// đọc một số nguyên từ stdin, bỏ ký tự xuống dòng, loại bỏ khoảng trắng ở đầu và cuối chuỗi
    char buffer[64];// bộ đệm để đọc chuỗi từ stdin
    char *end;// con trỏ để xác định vị trí ký tự không phải số trong chuỗi
    long value;// biến để lưu giá trị số nguyên đọc được

    for (;;) {
        if (!docMotDong(prompt, buffer, sizeof(buffer))) return 0;// hết dữ liệu
        if (strcmp(buffer, "b") == 0 || strcmp(buffer, "B") == 0) {// người dùng muốn quay lại menu trước
            return -1;
        }
        errno = 0;// đặt errno về 0 trước khi gọi strtol để kiểm tra lỗi
        end = NULL;// đặt con trỏ end về NULL trước khi gọi strtol
        value = strtol(buffer, &end, 10);//strtol: chuyển chuỗi sang số nguyên, end trỏ vào ký tự đầu tiên không phải số

        while (end != NULL && (*end == ' ' || *end == '\t')) {// bỏ qua khoảng trắng ở cuối chuỗi
            ++end;// di chuyển con trỏ end sang ký tự tiếp theo
        }
        if (errno == 0 && end != buffer && end != NULL && *end == '\0'&& //đã đọc hết cả chuỗi, không còn ký tự lạ phía sau errno == 0	không bị tràn số (số quá lớn) &&end != buffer là đã đọc được ít nhất 1 chữ số
            value >= minimum && value <= maximum) { //nằm trong khoảng cho phép
            return (int)value;// trả về giá trị số nguyên đọc được
        }
        printf("Vui long nhap so tu %d den %d.\n", minimum, maximum);
    }
}

static long long docSoTien(const char *prompt) {// đọc một số nguyên dương từ stdin, bỏ ký tự xuống dòng, loại bỏ khoảng trắng ở đầu và cuối chuỗi
    char buffer[64];// bộ đệm để đọc chuỗi từ stdin
    char *end;// Trỏ tới vị trí strtoll() dừng chuyển đổi
    long long value;//  Lưu giá trị số nguyên do strtoll() trả về

    for (;;) {
        if (!docMotDong(prompt, buffer, sizeof(buffer))) return -1;
        if (strcmp(buffer, "b") == 0 || strcmp(buffer, "B") == 0) {
            return -1;
        }
        errno = 0;// đặt errno về 0 trước khi gọi strtoll để kiểm tra lỗi
        end = NULL;
        value = strtoll(buffer, &end, 10);

        while (end != NULL && (*end == ' ' || *end == '\t')) {
            ++end;
        }
        if (errno == 0 && end != buffer && end != NULL && *end == '\0' &&
            value > 0) {
            return value;
        }
        printf("Vui long nhap so tien nguyen duong.\n");
    }
}
static int kiemTraGioHopLe(const char *text) {
    if (strlen(text) != 5 || text[2] != ':') {// phải dài 5 và có ':' ở giữa
        return 0;
    }
    if (text[0] < '0' || text[0] > '2' || text[1] < '0' || text[1] > '9' ||
        text[3] < '0' || text[3] > '5' || text[4] < '0' || text[4] > '9') {
        return 0;
    }
    return (text[0] - '0') * 10 + (text[1] - '0') < 24;// trừ ký tự để ra số thật
}

static int docGio(const char *prompt, char *buffer, size_t size) {
    for (;;) {
        if (!docChuoiKhongRong(prompt, buffer, size)) {
            return 0;
        }
        if (kiemTraGioHopLe(buffer)) {
            return 1;
        }
        printf("Thoi gian khong hop le. Hay nhap dang HH:MM (vd 08:30).\n");
    }
}

static int themVaoHangDoi(HeThongDonHang *system, NutDonHang *order_node);// thêm một đơn hàng vào cuối Queue

static int themDonVaoDanhSach(HeThongDonHang *system, const DonHang *order) {// thêm một đơn hàng vào cuối danh sách liên kết
    NutDonHang *node;// nút mới để thêm vào danh sách liên kết
    NutDonHang *tail;// con trỏ tới nút cuối cùng trong danh sách liên kết

    node = (NutDonHang *)calloc(1, sizeof(NutDonHang));
    if (node == NULL) {// hết bộ nhớ thì xin thất bại
        return 0;
    }
    node->order = *order;// chép nội dung đơn vào nút

    if (system->orders == NULL) {// danh sách rỗng
        system->orders = node;// nút mới thành head
    } else {
        tail = system->orders;
        while (tail->next != NULL) {// đi đến nút cuối
            tail = tail->next;
        }
        tail->next = node;// gắn nút mới sau nút cuối
    }

    if (!themVaoHangDoi(system, node)) {// nếu không thêm được vào Queue thì xóa nút vừa tạo
        if (system->orders == node) {// nếu nút vừa tạo là nút đầu tiên thì danh sách rỗng
            system->orders = NULL;// danh sách rỗng
        } else {// nếu nút vừa tạo không phải là nút đầu tiên thì tìm nút trước đó để gỡ nút vừa tạo
            tail->next = NULL;
        }
        free(node);
        return 0;
    }
    return 1;
}

static int khoiTaoDuLieuMau(HeThongDonHang *system) {// tạo dữ liệu mẫu để kiểm tra
    const DonHang mau[] = {
        {"DH001", "KH01", "09:15", 250000, STATUS_PENDING},
        {"DH002", "KH02", "08:30", 850000, STATUS_PENDING},
        {"DH003", "KH03", "10:05", 180000, STATUS_PENDING},
        {"DH004", "KH01", "07:45", 420000, STATUS_PENDING},
        {"DH005", "KH04", "11:00", 195000, STATUS_PENDING},
        {"DH006", "KH05", "08:30", 850000, STATUS_PENDING}
    };
    for (size_t i = 0; i < sizeof(mau) / sizeof(mau[0]); ++i) {
        if (!themDonVaoDanhSach(system, &mau[i])) return 0;
        system->next_order_number++;
    }
    return 1;
}
/* ==================== QUEUE ==================== */

static int themVaoHangDoi(HeThongDonHang *system, NutDonHang *order_node) {// thêm một đơn hàng vào cuối Queue
    NutHangDoi *node = (NutHangDoi *)malloc(sizeof(NutHangDoi));// cấp phát bộ nhớ cho nút Queue mới

    if (node == NULL) {// hết bộ nhớ thì xin thất bại
        return 0;
    }
    node->order_node = order_node;// trỏ tới nút đơn hàng trong Linked List
    node->next = NULL;// nút mới sẽ là nút cuối cùng nên next = NULL

    if (system->queue_rear == NULL) {
        system->queue_front = node;// nếu Queue rỗng thì front và rear đều trỏ tới nút mới
        system->queue_rear = node;// rear trỏ tới nút mới
    } else {// nếu Queue không rỗng thì gắn nút mới vào sau nút cuối
        system->queue_rear->next = node;// gắn sau nút cuối
        system->queue_rear = node;// rear dời sang nút mới
    }
    return 1;
}

static NutDonHang *layRaKhoiHangDoi(HeThongDonHang *system) {// lấy một đơn hàng từ đầu Queue
    NutHangDoi *front_node;// con trỏ tới nút đầu tiên trong Queue
    NutDonHang *order_node;// con trỏ tới nút đơn hàng trong Linked List

    if (system->queue_front == NULL) {// Queue rỗng thì trả về NULL
        return NULL;// không có đơn hàng nào để lấy ra
    }

    front_node = system->queue_front;// lưu lại nút đầu tiên trong Queue
    order_node = front_node->order_node;// lưu lại nút đơn hàng trong Linked List
    system->queue_front = front_node->next;// dời front sang nút tiếp theo
    if (system->queue_front == NULL) {// nếu Queue rỗng sau khi lấy ra thì rear cũng phải NULL
        system->queue_rear = NULL;// rear cũng trỏ tới NULL
    }
    free(front_node);// giải phóng bộ nhớ cho nút Queue đã lấy ra
    return order_node;// trả về nút đơn hàng trong Linked List
}

/* Huy mot don dang nam trong Queue, sau do dua don vao Stack. */
static NutDonHang *goDonKhoiHangDoiTheoMa(HeThongDonHang *system,// tìm và gỡ một đơn hàng ra khỏi Queue theo mã đơn hàng
                                          const char *order_id) {// trả về con trỏ tới nút đơn hàng trong Linked List nếu tìm thấy, NULL nếu không tìm thấy
    NutHangDoi *current = system->queue_front;// con trỏ tới nút hiện tại trong Queue
    NutHangDoi *previous = NULL;// con trỏ tới nút trước đó trong Queue

    while (current != NULL) {
        if (strcmp(current->order_node->order.id, order_id) == 0) {// tìm thấy đơn hàng cần gỡ
            NutDonHang *order_node = current->order_node;// lưu lại con trỏ tới nút đơn hàng trong Linked List

            if (previous == NULL) {
                system->queue_front = current->next;// nếu nút cần gỡ là nút đầu tiên thì dời front sang nút tiếp theo
            } else {
                previous->next = current->next;// nếu nút cần gỡ không phải là nút đầu tiên thì nối nút trước đó với nút tiếp theo của nút cần gỡ
            }
            if (system->queue_rear == current) {
                system->queue_rear = previous;// nếu nút cần gỡ là nút cuối cùng thì dời rear sang nút trước đó
            }
            free(current);// giải phóng bộ nhớ cho nút Queue đã gỡ
            return order_node;
        }
        previous = current;// lưu lại nút trước đó
        current = current->next;// di chuyển con trỏ tới nút tiếp theo trong Queue
    }
    return NULL;// không tìm thấy đơn hàng cần gỡ
}

/* ==================== STACK ==================== */

static int dayVaoNganXep(HeThongDonHang *system, NutDonHang *order_node) {// thêm một đơn hàng vào đầu Stack
    NutNganXep *node = (NutNganXep *)malloc(sizeof(NutNganXep));// cấp phát bộ nhớ cho nút Stack mới

    if (node == NULL) {
        return 0;// hết bộ nhớ thì xin thất bại
    }
    node->order_node = order_node;// trỏ tới nút đơn hàng trong Linked List
    node->next = system->canceled_top;// nút mới sẽ trỏ tới nút trên cùng hiện tại
    system->canceled_top = node;// dời top sang nút mới
    return 1;// thành công
}

static NutDonHang *layRaKhoiNganXep(HeThongDonHang *system) {
    NutNganXep *top_node;
    NutDonHang *order_node;

    if (system->canceled_top == NULL) {
        return NULL;// Stack rỗng thì trả về NULL
    }

    top_node = system->canceled_top;// lưu lại nút trên cùng trong Stack
    order_node = top_node->order_node;// lưu lại con trỏ tới nút đơn hàng trong Linked List
    system->canceled_top = top_node->next;// dời top sang nút tiếp theo
    free(top_node);
    return order_node;// trả về con trỏ tới nút đơn hàng trong Linked List
}

/* ==================== LINKED LIST + TAO DON ==================== */

static int taoDonHang(HeThongDonHang *system) {
    NutDonHang *node;// nút mới để thêm vào danh sách liên kết
    NutDonHang *tail = NULL;// con trỏ tới nút cuối cùng trong danh sách liên kết
    char customer_id[MAX_CUSTOMER_ID];// chuỗi tối đa 79 ký tự + '\0'
    char placed_at[MAX_TIME];

    node = (NutDonHang *)calloc(1, sizeof(NutDonHang));// cấp phát bộ nhớ cho nút mới
    if (node == NULL) {// hết bộ nhớ thì xin thất bại
        printf("Khong du bo nho de tao don.\n");
        return 0;
    }

    printf("Nhap B de huy thao tac va quay lai menu truoc.\n");// in ra hướng dẫn hủy thao tác
    if (!docChuoiKhongRong("Ma khach hang: ", customer_id, sizeof(customer_id)) || // kiểm tra xem người dùng có nhập vào một chuỗi không rỗng không
        !docGio("Thoi gian dat (HH:MM): ", placed_at, sizeof(placed_at))) {// kiểm tra xem người dùng có nhập vào một chuỗi thời gian hợp lệ không
        free(node);
        printf("Da huy thao tac.\n");
        return 0;
    }
    node->order.total = docSoTien("Tong tien: ");// kiểm tra xem người dùng có nhập vào một số nguyên dương hợp lệ không
    if (node->order.total < 0) {
        free(node);
        printf("Da huy thao tac.\n");
        return 0;
    }

    if (system->next_order_number == INT_MAX) {//Hết mã đơn
        free(node);
        puts("Da het ma don hang.");
        return 0;
    }
    snprintf(node->order.id, sizeof(node->order.id),// tạo mã đơn hàng
             "DH%03d", system->next_order_number++);// tăng số thứ tự tiếp theo để tạo mã đơn hàng mới

    strncpy(node->order.customer_id, customer_id, sizeof(node->order.customer_id) - 1);// chép chuỗi customer_id vào node->order.customer_id, đảm bảo không vượt quá kích thước mảng
    strncpy(node->order.placed_at, placed_at,// chép chuỗi placed_at vào node->order.placed_at, đảm bảo không vượt quá kích thước mảng
            sizeof(node->order.placed_at) - 1);// đảm bảo không vượt quá kích thước mảng
    node->order.status = STATUS_PENDING;// đặt trạng thái đơn hàng là đang chờ xử lý

    /* Noi node vao cuoi Linked List. */
    if (system->orders == NULL) {
        system->orders = node;// nếu danh sách liên kết rỗng thì node trở thành nút đầu tiên
    } else {
        tail = system->orders;
        while (tail->next != NULL) {// nếu danh sách liên kết không rỗng thì đi đến nút cuối cùng
            tail = tail->next;// đi đến nút cuối cùng

        }
        tail->next = node;// gắn node vào cuối danh sách liên kết 
    }

    /* Don moi duoc dua vao cuoi Queue. */
    if (!themVaoHangDoi(system, node)) {// nếu không thêm được vào Queue thì xóa nút vừa tạo
        printf("Khong du bo nho de them don vao Queue.\n");
        if (system->orders == node) {
            system->orders = NULL;// nếu nút vừa tạo là nút đầu tiên thì danh sách rỗng
        } else {
            tail->next = NULL;// nếu nút vừa tạo không phải là nút đầu tiên thì tìm nút trước đó để gỡ nút vừa tạo
        }
        free(node);
        return 0;
    }


    printf("Da tao don %s. Don dang o trang thai CHO_XU_LY.\n",
           node->order.id);// in ra thông báo đã tạo đơn hàng mới
    return 1;
}

/* ==================== HIEN THI ==================== */

static void inMotDon(const DonHang *order) {
    printf("%-6s | %-20s | %-5s | %10lld | %s\n",// in ra thông tin của một đơn hàng
           order->id,// in ra mã đơn hàng
           order->customer_id,// in ra mã khách hàng
           order->placed_at,// in ra thời gian đặt hàng
           order->total,// in ra tổng tiền
           tenTrangThai(order->status));// in ra trạng thái đơn hàng
}

static void inTieuDeBang(void) {// in ra tiêu đề của bảng hiển thị danh sách đơn hàng
    printf("%-6s | %-20s | %-5s | %10s | %s\n",
           "MA_DON", "MA_KH", "GIO", "TONG_TIEN", "TRANG_THAI");
    printf("---------------------------------------------------------------------\n");// in ra dòng phân cách
}

static void hienThiDanhSachLienKet(const HeThongDonHang *system) {// hiển thị danh sách liên kết các đơn hàng
    const NutDonHang *current = system->orders;// con trỏ tới nút hiện tại trong danh sách liên kết

    printf("\nDANH SACH LIEN KET\n");
    inTieuDeBang();
    if (current == NULL) {
        printf("Danh sach dang rong.\n");
        return;
    }
    while (current != NULL) {
        inMotDon(&current->order);// in ra thông tin của đơn hàng hiện tại
        current = current->next;// di chuyển con trỏ tới nút tiếp theo trong danh sách liên kết
    }
}

static void hienThiHangDoi(const HeThongDonHang *system) {
    const NutHangDoi *current = system->queue_front;// con trỏ tới nút hiện tại trong Queue

    printf("\nQUEUE - xu ly vao truoc ra truoc\n");
    inTieuDeBang();
    if (current == NULL) {
        printf("Queue dang rong.\n");
        return;
    }
    while (current != NULL) {
        inMotDon(&current->order_node->order);// in ra thông tin của đơn hàng hiện tại
        current = current->next;// di chuyển con trỏ tới nút tiếp theo trong Queue
    }
}

static void hienThiNganXep(const HeThongDonHang *system) {// con trỏ tới nút hiện tại trong Stack
    const NutNganXep *current = system->canceled_top;// con trỏ tới nút hiện tại trong Stack

    printf("\nSTACK - don huy gan nhat nam o tren cung\n");
    inTieuDeBang();
    if (current == NULL) {
        printf("Stack dang rong.\n");
        return;
    }
    while (current != NULL) {
        inMotDon(&current->order_node->order);// in ra thông tin của đơn hàng hiện tại
        current = current->next;// di chuyển con trỏ tới nút tiếp theo trong Stack
    }
}

static void xuLyDonTiepTheo(HeThongDonHang *system) {// xử lý đơn hàng tiếp theo trong Queue
    NutDonHang *order_node = layRaKhoiHangDoi(system);// lấy ra nút đơn hàng tiếp theo trong Queue

    if (order_node == NULL) {
        printf("Khong co don nao trong Queue.\n");
        return;
    }
    order_node->order.status = STATUS_PROCESSED;// cập nhật trạng thái đơn hàng là đã xử lý
    printf("Da xu ly don %s - %s.\n",
           order_node->order.id, order_node->order.customer_id);// in ra thông báo đã xử lý đơn hàng
}

static void huyDonDangCho(HeThongDonHang *system) {// hủy một đơn hàng đang chờ xử lý trong Queue và đưa vào Stack
    char order_id[MAX_ID];
    NutDonHang *order_node;// con trỏ tới nút đơn hàng trong Linked List

    printf("Nhap B de quay lai menu truoc.\n");
    if (!docChuoiKhongRong("Nhap ma don muon huy (vi du DH001): ",
                           order_id, sizeof(order_id))) {// kiểm tra xem người dùng có nhập vào một chuỗi không rỗng không
        printf("Da huy thao tac.\n");
        return;
    }
    NutHangDoi *current = system->queue_front;// con trỏ tới nút hiện tại trong Queue
    while (current && strcmp(current->order_node->order.id, order_id) != 0)// tìm kiếm nút đơn hàng trong Queue theo mã đơn hàng
        current = current->next;// di chuyển con trỏ tới nút tiếp theo trong Queue
    if (!current) {// nếu không tìm thấy đơn hàng trong Queue thì thông báo lỗi
        printf("Khong tim thay don dang cho co ma %s.\n", order_id);
        return;
    }
    order_node = current->order_node;// lưu lại con trỏ tới nút đơn hàng trong Linked List
    if (!dayVaoNganXep(system, order_node)) {// nếu không thêm được vào Stack thì thông báo lỗi
        puts("Khong du bo nho de huy don.");
        return;
    }
    goDonKhoiHangDoiTheoMa(system, order_id);// gỡ đơn hàng ra khỏi Queue
    order_node->order.status = STATUS_CANCELED;// cập nhật trạng thái đơn hàng là đã hủy
    printf("Da huy don %s va dua vao Stack.\n", order_id);
}

static void khoiPhucDonVuaHuy(HeThongDonHang *system) {
    if (!system->canceled_top) {// nếu Stack rỗng thì thông báo lỗi
        puts("Stack khong co don de khoi phuc.");
        return;
    }
    NutDonHang *order_node = system->canceled_top->order_node;// lấy ra nút đơn hàng trên cùng trong Stack
    if (!themVaoHangDoi(system, order_node)) {// nếu không thêm được vào Queue thì thông báo lỗi
        puts("Khong du bo nho de dua don tro lai Queue.");
        return;
    }
    layRaKhoiNganXep(system);// gỡ đơn hàng ra khỏi Stack
    order_node->order.status = STATUS_PENDING;// cập nhật trạng thái đơn hàng là đang chờ xử lý
    printf("Da khoi phuc don %s va dua lai vao Queue.\n",
           order_node->order.id);// in ra thông báo đã khôi phục đơn hàng và đưa lại vào Queue
}

/* ==================== BUBBLE SORT ==================== */

static int canDoiCho(const DonHang *left, const DonHang *right, int mode) {// kiểm tra xem có thể đổi chỗ hai đơn hàng hay không dựa trên chế độ sắp xếp
    if (mode == 1 && left->total != right->total) {// nếu chế độ sắp xếp là tăng dần theo tổng tiền và tổng tiền của hai đơn hàng khác nhau thì đổi chỗ
        return left->total > right->total;// nếu tổng tiền của đơn hàng bên trái lớn hơn tổng tiền của đơn hàng bên phải thì đổi chỗ
    }
    if (mode == 2 && left->total != right->total) {// nếu chế độ sắp xếp là giảm dần theo tổng tiền và tổng tiền của hai đơn hàng khác nhau thì đổi chỗ
        return left->total < right->total;// nếu tổng tiền của đơn hàng bên trái nhỏ hơn tổng tiền của đơn hàng bên phải thì đổi chỗ
    }
    if (mode == 3 && strcmp(left->placed_at, right->placed_at) != 0) {// nếu chế độ sắp xếp là tăng dần theo thời gian đặt hàng và thời gian đặt hàng của hai đơn hàng khác nhau thì đổi chỗ
        return strcmp(left->placed_at, right->placed_at) > 0;// nếu thời gian đặt hàng của đơn hàng bên trái lớn hơn thời gian đặt hàng của đơn hàng bên phải thì đổi chỗ
    }
    if (mode == 4 && strcmp(left->placed_at, right->placed_at) != 0) {// nếu chế độ sắp xếp là giảm dần theo thời gian đặt hàng và thời gian đặt hàng của hai đơn hàng khác nhau thì đổi chỗ
        return strcmp(left->placed_at, right->placed_at) < 0;// nếu thời gian đặt hàng của đơn hàng bên trái nhỏ hơn thời gian đặt hàng của đơn hàng bên phải thì đổi chỗ
    }
    return strcmp(left->id, right->id) > 0;
}

static void sapXepNoiBotVaHienThi(HeThongDonHang *system) {// sắp xếp danh sách liên kết các đơn hàng theo chế độ sắp xếp và hiển thị kết quả
    NutDonHang *sorted = NULL;// con trỏ tới nút cuối cùng đã được sắp xếp trong danh sách liên kết
    int mode;
    if (!system->orders) {
        printf("Danh sach dang rong.\n");
        return;
    }

    printf("\n1. Tong tien tang dan\n");
    printf("2. Tong tien giam dan\n");
    printf("3. Thoi gian tang dan\n");
    printf("4. Thoi gian giam dan\n");
    printf("B. Quay lai menu truoc (hoac 0)\n");
    mode = docSoNguyen("Chon cach sap xep: ", 0, 4);// đọc chế độ sắp xếp từ người dùng
    if (mode <= 0) {// nếu người dùng chọn quay lại menu trước hoặc nhập sai thì thoát khỏi hàm
        return;
    }

    /* Doi lien ket hai nut ke nhau, giu dia chi don cho Queue va Stack. Queue và Stack đang trỏ tới các nút này. Nếu chép dữ liệu qua lại giữa các nút thì "đơn DH001" có thể bị chuyển sang nút khác, còn Queue vẫn trỏ vào nút cũ và sẽ trỏ nhầm đơn.Đổi liên kết thì nút giữ nguyên địa chỉ, nên Queue và Stack không bị ảnh hưởng.*/
    int swapped;
    do {
        NutDonHang **link = &system->orders;// con trỏ tới con trỏ của nút hiện tại trong danh sách liên kết
        swapped = 0;// đầu mỗi lượt: giả sử chưa đổi gì
        while ((*link)->next != sorted) {// nếu nút tiếp theo chưa phải là nút cuối cùng đã được sắp xếp thì tiếp tục so sánh
            NutDonHang *left = *link;// con trỏ tới nút hiện tại trong danh sách liên kết
            NutDonHang *right = left->next;// con trỏ tới nút tiếp theo trong danh sách liên kết
            if (canDoiCho(&left->order, &right->order, mode)) {// nếu cần đổi chỗ hai nút thì thực hiện đổi liên kết
                left->next = right->next; // left trỏ tới nút sau right
                right->next = left;// right trỏ tới left
                *link = right;// gắn ô đang trỏ vào left (là head hoặc next của nút trước) sang right
                swapped = 1;// có đổi chỗ → ghi nhớ
            }
            link = &(*link)->next;// di chuyển con trỏ tới con trỏ của nút tiếp theo trong danh sách liên kết
        }
        sorted = *link;// cập nhật con trỏ tới nút cuối cùng đã được sắp xếp trong danh sách liên kết
    } while (swapped && system->orders != sorted);// lượt vừa rồi có đổi thì chạy thêm lượt nữa

    puts("KET QUA BUBBLE SORT");
    hienThiDanhSachLienKet(system);// hiển thị danh sách liên kết các đơn hàng sau khi sắp xếp
}

static void giaiPhongHeThong(HeThongDonHang *system) {
    NutHangDoi *queue_current = system->queue_front;
    NutNganXep *stack_current = system->canceled_top;// con trỏ tới nút hiện tại trong Stack
    NutDonHang *order_current = system->orders;

    while (queue_current != NULL) {
        NutHangDoi *next = queue_current->next;// lưu nút sau TRƯỚC
        free(queue_current);// rồi mới giải phóng nút này
        queue_current = next;// di chuyển con trỏ tới nút tiếp theo trong Queue
    }
    while (stack_current != NULL) {
        NutNganXep *next = stack_current->next;// lưu nút sau TRƯỚC
        free(stack_current);
        stack_current = next;
    }
    while (order_current != NULL) {
        NutDonHang *next = order_current->next;
        free(order_current);
        order_current = next;
    }
}

static void inMenuChinh(void) {// in ra menu chính của chương trình
    printf("\n================ QUAN LY DON HANG ================\n");
    printf("1. Quan ly Queue don hang\n");
    printf("2. Quan ly Stack don huy\n");
    printf("3. Danh sach lien ket\n");
    printf("4. Sap xep Bubble Sort\n");
    printf("B. Hien lai menu chinh\n");
    printf("0. Thoat\n");
    printf("=================================================\n");
}

static void chayMenuHangDoi(HeThongDonHang *system) {// chạy menu quản lý Queue đơn hàng
    int choice;

    do {// vòng lặp vô hạn để hiển thị menu và xử lý lựa chọn của người dùng
        printf("\n=============== QUEUE DON HANG ===============\n");
        printf("1. Tao don hang\n");
        printf("2. Xu ly don tiep theo (FIFO)\n");
        printf("3. Huy don dang cho (dua vao Stack)\n");
        printf("4. Xem Queue dang cho xu ly\n");
        printf("B. Quay lai menu truoc (hoac 0)\n");
        choice = docSoNguyen("Chon chuc nang: ", 0, 4);
        if (choice < 0) {// nếu người dùng chọn quay lại menu trước hoặc nhập sai thì thoát khỏi hàm
            choice = 0;// đặt choice = 0 để thoát khỏi vòng lặp
        }

        switch (choice) {
            case 1: taoDonHang(system); break;
            case 2: xuLyDonTiepTheo(system); break;
            case 3: huyDonDangCho(system); break;
            case 4: hienThiHangDoi(system); break;
            default: break;//
        }
    } while (choice != 0);
}

static void chayMenuNganXep(HeThongDonHang *system) {
    int choice;

    do {
        printf("\n=============== STACK DON HUY ================\n");
        printf("1. Khoi phuc don vua huy\n");
        printf("2. Xem Stack don da huy\n");
        printf("B. Quay lai menu truoc (hoac 0)\n");
        choice = docSoNguyen("Chon chuc nang: ", 0, 2);
        if (choice < 0) {
            choice = 0;
        }

        switch (choice) {
            case 1: khoiPhucDonVuaHuy(system); break;
            case 2: hienThiNganXep(system); break;// in ra danh sách Stack đơn hàng đã hủy
            default: break;
        }
    } while (choice != 0);
}

static void traCuuDonHang(const HeThongDonHang *system) {// tìm kiếm một đơn hàng trong danh sách liên kết theo mã đơn hàng
    char id[MAX_ID];
    if (!docChuoiKhongRong("Nhap ma don can tra: ", id, sizeof(id))) return;// kiểm tra xem người dùng có nhập vào một chuỗi không rỗng không
    for (const NutDonHang *p = system->orders; p; p = p->next) {// duyệt qua danh sách liên kết các đơn hàng
        if (strcmp(id, p->order.id) == 0) {// nếu tìm thấy đơn hàng có mã trùng với id thì in ra thông tin của đơn hàng đó
            inTieuDeBang();
            inMotDon(&p->order);
            return;// kết thúc hàm sau khi tìm thấy đơn hàng
        }
    }
    printf("Khong tim thay don %s.\n", id);// nếu không tìm thấy đơn hàng có mã trùng với id thì in ra thông báo Khong tim thay don
}

static void timDonLonNhat(const HeThongDonHang *system) {// tìm kiếm đơn hàng có tổng tiền lớn nhất trong danh sách liên kết
    if (!system->orders) {// nếu danh sách liên kết rỗng thì thông báo lỗi
        puts("Danh sach dang rong.");
        return;
    }
    long long max = system->orders->order.total;// khởi tạo max bằng tổng tiền của đơn hàng đầu tiên trong danh sách liên kết
    for (const NutDonHang *p = system->orders->next; p; p = p->next) { // duyệt qua danh sách liên kết các đơn hàng bắt đầu từ nút thứ hai
        if (p->order.total > max) max = p->order.total;// cập nhật max nếu tìm thấy đơn hàng có tổng tiền lớn hơn max
    }
    inTieuDeBang();// in ra tiêu đề của bảng hiển thị danh sách đơn hàng
    for (const NutDonHang *p = system->orders; p; p = p->next) {// duyệt qua danh sách liên kết các đơn hàng để in ra các đơn hàng có tổng tiền bằng max
        if (p->order.total == max) inMotDon(&p->order);// in ra thông tin của đơn hàng có tổng tiền bằng max
    }
}

static void thongKeDoanhThu(const HeThongDonHang *system) {// thống kê doanh thu từ các đơn hàng đã xử lý trong danh sách liên kết
    /* Doanh thu chi tinh tong tien cua cac don da xu ly. */
    long long sum = 0;// khởi tạo biến sum để tính tổng doanh thu từ các đơn hàng đã xử lý
    puts("Doanh thu chi tinh cac don DA_XU_LY.");
    for (const NutDonHang *p = system->orders; p; p = p->next) {// duyệt qua danh sách liên kết các đơn hàng
        if (p->order.status == STATUS_PROCESSED) {// nếu đơn hàng đã được xử lý thì cộng tổng tiền của đơn hàng đó vào biến sum
            if (p->order.total > LLONG_MAX - sum) {// nếu tổng tiền của đơn hàng vượt quá giới hạn của kiểu dữ liệu long long thì thông báo lỗi
                puts("Tong doanh thu vuot gioi han bieu dien.");
                return;
            }
            sum += p->order.total;// cộng tổng tiền của đơn hàng vào biến sum
        }
    }
    printf("Doanh thu: %lld\n", sum);// in ra tổng doanh thu từ các đơn hàng đã xử lý
}

static void chayMenuDanhSachLienKet(HeThongDonHang *system) {// chạy menu quản lý danh sách liên kết các đơn hàng
    int choice;

    do {
        printf("\n============= DANH SACH LIEN KET =============\n");
        printf("1. Xem danh sach don hang\n");// nếu người dùng chọn xem danh sách đơn hàng thì hiển thị danh sách liên kết các đơn hàng
        printf("2. Tra cuu theo ma\n3. Don co tong tien lon nhat\n4. Thong ke doanh thu");// in ra các lựa chọn trong menu quản lý danh sách liên kết các đơn hàng
        printf("B. Quay lai menu truoc (hoac 0)\n");
        choice = docSoNguyen("Chon chuc nang: ", 0, 4);
        if (choice < 0) {
            choice = 0;
        }
        if (choice == 1) {// nếu người dùng chọn xem danh sách đơn hàng thì hiển thị danh sách liên kết các đơn hàng
            hienThiDanhSachLienKet(system);
        } else if (choice == 2) {
            traCuuDonHang(system);
        } else if (choice == 3) {
            timDonLonNhat(system);
        } else if (choice == 4) {
            thongKeDoanhThu(system);
        }
    } while (choice != 0);// nếu người dùng chọn quay lại menu trước hoặc nhập sai thì thoát khỏi hàm
}

static void chayMenuSapXep(HeThongDonHang *system) {// chạy menu sắp xếp danh sách liên kết các đơn hàng
    int choice;

    do {
        printf("\n=============== BUBBLE SORT ==================\n");
        printf("1. Sap xep danh sach\n");
        printf("B. Quay lai menu truoc (hoac 0)\n");
        choice = docSoNguyen("Chon chuc nang: ", 0, 1);
        if (choice < 0) {
            choice = 0;
        }
        if (choice == 1) {
            sapXepNoiBotVaHienThi(system);
        }
    } while (choice != 0);
}

int main(void) {
    HeThongDonHang system = {0};// khởi tạo hệ thống quản lý đơn hàng với tất cả các con trỏ và biến được đặt về NULL hoặc 0
    int choice;

    system.next_order_number = 1;// khởi tạo số thứ tự tiếp theo để tạo mã đơn hàng mới
    printf("HE THONG QUAN LY VA XU LY DON HANG\n");
    if (!khoiTaoDuLieuMau(&system)) {// nếu không tạo được dữ liệu mẫu thì thông báo lỗi và giải phóng bộ nhớ đã cấp phát
        puts("Khong du bo nho de tao du lieu mau.");
        giaiPhongHeThong(&system);// giải phóng bộ nhớ đã cấp phát cho hệ thống quản lý đơn hàng
        return EXIT_FAILURE;// kết thúc chương trình với mã lỗi
    }

    do {
        inMenuChinh();// in ra menu chính của chương trình
        choice = docSoNguyen("Chon muc: ", 0, 4);

        switch (choice) {
            case 1: chayMenuHangDoi(&system); break;
            case 2: chayMenuNganXep(&system); break;
            case 3: chayMenuDanhSachLienKet(&system); break;
            case 4: chayMenuSapXep(&system); break;
            case 0:
                printf("Ket thuc chuong trinh.\n");
                break;
            default:// nếu người dùng chọn quay lại menu trước hoặc nhập sai thì thoát khỏi hàm
                break;
        }
    } while (choice != 0);// nếu người dùng chọn thoát khỏi chương trình thì kết thúc vòng lặp

    giaiPhongHeThong(&system);
    return 0;// kết thúc chương trình với mã thành công
}
/*bién long long Thay cho int.

int chứa tối đa khoảng 2,1 tỷ.
long long chứa tối đa khoảng 9,2 × 10¹⁸.
fgets thay scanf vì scanf không giới hạn độ dài (dễ tràn mảng), dừng ở khoảng trắng, và kẹt khi người dùng gõ chữ thay vì số. fgets đọc cả dòng, có giới hạn, nên an toàn hơn.
Dùng	               Thay cho	           Vì sao
long long	           int	               tiền cộng dồn có thể vượt 2,1 tỷ
strtol / strtoll       scanf("%d")	       báo được chuỗi có phải số hợp lệ không, và dừng ở đâu
snprintf	           sprintf	           không bao giờ ghi quá kích thước buffer
strncpy	               strcpy	           giới hạn số ký tự chép, không tràn
strcmp(...) == 0	   ==	               so nội dung chuỗi, không so địa chỉ
memmove	               memcpy	           an toàn khi hai vùng nhớ chồng nhau
calloc	               malloc	           xóa vùng nhớ về 0, nên next tự là NULL
Đổi liên kết khi sort  đổi dữ liệu	       giữ địa chỉ nút để Queue và Stack không bị lệch
Queue/Stack giữcontrỏ  giữ bản sao đơn	   mỗi đơn chỉ một bản, sửa một chỗ là đủ*/
