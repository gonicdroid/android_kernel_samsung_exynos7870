#include <linux/fs.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <asm/setup.h>

static char new_command_line[COMMAND_LINE_SIZE];

static int cmdline_proc_show(struct seq_file *m, void *v)
{
	seq_printf(m, "%s\n", new_command_line);
	return 0;
}

static int cmdline_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, cmdline_proc_show, NULL);
}

static const struct file_operations cmdline_proc_fops = {
	.open		= cmdline_proc_open,
	.read		= seq_read,
	.llseek		= seq_lseek,
	.release	= single_release,
};

/* Replace an existing flag's value or append it within COMMAND_LINE_SIZE. */
static void patch_flag(char *cmd, const char *flag, const char *val)
{
	size_t flag_len = strlen(flag);
	size_t val_len = strlen(val);
	size_t cmd_len = strlen(cmd);
	char *p = cmd;

	while ((p = strstr(p, flag)) != NULL) {
		if (p == cmd || *(p - 1) == ' ') {
			char *val_start = p + flag_len;
			char *val_end = strchr(val_start, ' ');
			size_t old_len = val_end ? (size_t)(val_end - val_start) : strlen(val_start);
			size_t tail_len = val_end ? strlen(val_end) : 0;

			if (cmd_len - old_len + val_len >= COMMAND_LINE_SIZE)
				return;

			memmove(val_start + val_len, val_start + old_len, tail_len + 1);
			memcpy(val_start, val, val_len);
			return;
		}
		p += flag_len;
	}

	if (cmd_len + 1 + flag_len + val_len < COMMAND_LINE_SIZE) {
		if (cmd_len > 0)
			cmd[cmd_len++] = ' ';
		memcpy(cmd + cmd_len, flag, flag_len);
		memcpy(cmd + cmd_len + flag_len, val, val_len + 1);
	}
}

static int __init proc_cmdline_init(void)
{
	strlcpy(new_command_line, saved_command_line, sizeof(new_command_line));
	patch_flag(new_command_line, "androidboot.warranty_bit=", "0");
	patch_flag(new_command_line, "androidboot.verifiedbootstate=", "green");
	patch_flag(new_command_line, "androidboot.flash.locked=", "1");

	proc_create("cmdline", 0, NULL, &cmdline_proc_fops);
	return 0;
}
fs_initcall(proc_cmdline_init);
