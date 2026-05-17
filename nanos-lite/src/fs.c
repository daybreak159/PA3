#include "fs.h"

typedef struct
{
    char*  name;
    size_t size;
    off_t  disk_offset;
    off_t  open_offset;
} Finfo;

enum
{
    FD_STDIN,
    FD_STDOUT,
    FD_STDERR,
    FD_FB,
    FD_EVENTS,
    FD_DISPINFO,
    FD_NORMAL
};

/* This is the information about all files in disk. */
static Finfo file_table[] __attribute__((used)) = {
    {"stdin (note that this is not the actual stdin)", 0, 0, 0},
    {"stdout (note that this is not the actual stdout)", 0, 0, 0},
    {"stderr (note that this is not the actual stderr)", 0, 0, 0},
    [FD_FB]       = {"/dev/fb", 0, 0, 0},
    [FD_EVENTS]   = {"/dev/events", 0, 0, 0},
    [FD_DISPINFO] = {"/proc/dispinfo", 128, 0, 0},
#include "files.h"
};

#define NR_FILES (sizeof(file_table) / sizeof(file_table[0]))

size_t events_read(void* buf, size_t len);
void   dispinfo_read(void* buf, off_t offset, size_t len);
size_t dispinfo_filesz();
void   fb_write(const void* buf, off_t offset, size_t len);

static Finfo* get_file(int fd)
{
    if (fd < 0 || fd >= (int)NR_FILES)
    {
        panic("Invalid fd = %d", fd);
        __builtin_unreachable();
    }
    return &file_table[(size_t)fd];
}

void init_fs()
{
    file_table[FD_FB].size       = _screen.width * _screen.height * sizeof(uint32_t);
    file_table[FD_DISPINFO].size = dispinfo_filesz();
}

int fs_open(const char* pathname, int flags, int mode)
{
    (void)flags;
    (void)mode;

    for (int fd = 0; fd < NR_FILES; fd++)
    {
        if (strcmp(pathname, file_table[fd].name) == 0)
        {
            file_table[fd].open_offset = 0;
            return fd;
        }
    }

    panic("Cannot open file: %s", pathname);
    return -1;
}

size_t fs_read(int fd, void* buf, size_t len)
{
    Finfo* file = get_file(fd);

    size_t remain = file->size - file->open_offset;
    if (len > remain) { len = remain; }

    if (fd == FD_EVENTS) { return events_read(buf, len); }

    if (fd == FD_DISPINFO)
    {
        dispinfo_read(buf, file->open_offset, len);
        file->open_offset += len;
        return len;
    }

    if (fd < FD_NORMAL) { return 0; }

    void ramdisk_read(void* buf, off_t offset, size_t len);
    ramdisk_read(buf, file->disk_offset + file->open_offset, len);
    file->open_offset += len;
    return len;
}

size_t fs_write(int fd, const void* buf, size_t len)
{
    Finfo* file = get_file(fd);

    if (fd == FD_STDOUT || fd == FD_STDERR)
    {
        const char* str = buf;
        for (size_t i = 0; i < len; i++)
        {
            _putc(str[i]);
        }
        return len;
    }

    size_t remain = file->size - file->open_offset;
    if (len > remain) { len = remain; }

    if (fd == FD_FB)
    {
        fb_write(buf, file->open_offset, len);
        file->open_offset += len;
        return len;
    }

    if (fd < FD_NORMAL) { return 0; }

    void ramdisk_write(const void* buf, off_t offset, size_t len);
    ramdisk_write(buf, file->disk_offset + file->open_offset, len);
    file->open_offset += len;
    return len;
}

off_t fs_lseek(int fd, off_t offset, int whence)
{
    Finfo* file = get_file(fd);

    off_t new_offset = 0;
    switch (whence)
    {
        case SEEK_SET: new_offset = offset; break;
        case SEEK_CUR: new_offset = file->open_offset + offset; break;
        case SEEK_END: new_offset = file->size + offset; break;
        default: panic("Invalid whence = %d", whence);
    }

    assert(new_offset >= 0 && new_offset <= (off_t)file->size);
    file->open_offset = new_offset;
    return file->open_offset;
}

int fs_close(int fd)
{
    get_file(fd);
    return 0;
}

size_t fs_filesz(int fd)
{
    Finfo* file = get_file(fd);
    return file->size;
}
