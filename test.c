#include <sys/cdefs.h>
#include <sys/errno.h>
#include <sys/wait.h>
#include <sys/signal.h>
#include <sys/unistd.h>

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <bmd_plugin.h>

static FILE *out;
extern PLUGIN_DESC plugin_desc;

static int
test_initialize(void)
{
	FILE *fp;

	if ((fp = fopen("/tmp/test-plugin.log", "a")) == NULL)
		out = stdout;
	else
		out = fp;
	return 0;
}

static void
test_finalize(void)
{
	if (out != stdout)
		fclose(out);
}

static void
test_status_change(struct vm *vm __unused, nvlist_t *conf __unused)
{
}

static int test_parse_config(nvlist_t *conf __unused, const char *key __unused,
    const char *val __unused)
{

	return 0;
}

static void
test_reload_config(nvlist_t *new __unused, nvlist_t *old __unused)
{
}

static int
dump_vm_conf(struct vm_conf *conf, FILE *fp)
{
	int i;
	struct disk_conf *dc;
	struct sharefs_conf *sc;
	struct iso_conf *ic;
	struct net_conf *nc;
	struct passthru_conf *pc;
	struct bhyveload_env *be;
	struct bhyve_env *ev;
	struct cpu_pin *cp;
	struct hda_conf *hc;
	const static char *btype[] = { "no", "yes", "oneshot", "install",
		"always", "reboot" };
	const static char *hostbridge_str[] = { "none", "intel", "amd" };
	const static char *bool_str[] = { "false", "true" };
	const static char *hdr = "%18s = ";
	const static char *fmt = "%18s = %s\n";
	const static char *dfmt = "%18s = %d\n";
	const static char *nfmt = "%18s = %s%s%s%s,%s\n";
	char *p, *com, buf[32];

	fprintf(fp, fmt, "name", get_name(conf));
	fprintf(fp, dfmt, "owner", get_owner(conf));
	fprintf(fp, dfmt, "group", get_group(conf));
	fprintf(fp, dfmt, "ncpu", get_ncpu(conf));
	if ((cp = get_cpu_pin(conf))) {
		fprintf(fp, "%18s = %d:%d", "cpu_pin",
		    get_cpu_pin_vcpu(cp), get_cpu_pin_hostcpu(cp));
		while ((cp = next_cpu_pin(cp)))
			fprintf(fp, ", %d:%d", get_cpu_pin_vcpu(cp),
			    get_cpu_pin_hostcpu(cp));
		fprintf(fp, "\n");
	}
	fprintf(fp, fmt, "x2apic", bool_str[is_x2apic(conf)]);
	fprintf(fp, fmt, "memory", get_memory(conf));
	fprintf(fp, fmt, "wired_memory", bool_str[is_wired_memory(conf)]);
	fprintf(fp, fmt, "utctime", bool_str[is_utctime(conf)]);
	fprintf(fp, fmt, "reboot_on_change", bool_str[is_reboot_on_change(conf)]);
	fprintf(fp, fmt, "single_user", bool_str[is_single_user(conf)]);
	fprintf(fp, fmt, "install", bool_str[is_install(conf)]);
        for (i = 0; i < 4; i++)
		if ((com = get_com(conf, i)) != NULL) {
			snprintf(buf, sizeof(buf), "com%d", i);
			fprintf(fp, fmt, buf, com);
		}
	fprintf(fp, fmt, "debug_port", get_debug_port(conf));
	fprintf(fp, fmt, "boot", btype[get_boot(conf)]);
	fprintf(fp, dfmt, "boot_delay", get_boot_delay(conf));
	fprintf(fp, dfmt, "loader_timeout", get_loader_timeout(conf));
	fprintf(fp, dfmt, "stop_timeout", get_stop_timeout(conf));
	fprintf(fp, fmt, "loader", get_loader(conf));
	fprintf(fp, fmt, "bhyveload_loader", get_bhyveload_loader(conf));
	i = 0;
	BHYVELOAD_ENV_FOREACH(be, conf) {
		snprintf(buf, sizeof(buf), "bhyveload_env%d", i++);
		fprintf(fp, fmt, buf, get_bhyveload_env_env(be));
	}
	i = 0;
	BHYVE_ENV_FOREACH(ev, conf) {
		snprintf(buf, sizeof(buf), "bhyve_env%d", i++);
		fprintf(fp, fmt, buf, get_bhyve_env_env(ev));
	}
	fprintf(fp, fmt, "loadcmd", get_loadcmd(conf));
	fprintf(fp, fmt, "installcmd", get_installcmd(conf));
	fprintf(fp, fmt, "err_logfile", get_err_logfile(conf));
	fprintf(fp, fmt, "hostbrigde", hostbridge_str[get_hostbridge(conf)]);
	fprintf(fp, fmt, "virt_random", bool_str[is_virt_random(conf)]);

	if ((pc = get_passthru_conf(conf)) != NULL) {
		fprintf(fp, "%18s =", "passthru");
		while ((pc = next_passthru_conf(pc)) != NULL)
			fprintf(fp, " %s", get_passthru_conf_devid(pc));
		fprintf(fp, "\n");
	}

	if (get_tpm_dev(conf)) {
		if (get_tpm_version(conf))
			fprintf(fp, "%18s = %s:%s:%s\n", "tpm",
			    get_tpm_type(conf),
			    get_tpm_dev(conf),
			    get_tpm_version(conf));
		else
			fprintf(fp, "%18s = %s:%s\n", "tpm",
			    get_tpm_type(conf),
			    get_tpm_dev(conf));
	}

	i = 0;
	DISK_CONF_FOREACH(dc, conf) {
		snprintf(buf, sizeof(buf), "disk%d", i++);
		fprintf(fp, "%18s = %s", buf, get_disk_conf_type(dc));
		if (is_disk_conf_nocache(dc))
			fprintf(fp, ":nocache");
		if (is_disk_conf_direct(dc))
			fprintf(fp, ":direct");
		if (is_disk_conf_readonly(dc))
			fprintf(fp, ":readonly");
		if (is_disk_conf_nodelete(dc))
			fprintf(fp, ":nodelete");
		if (is_disk_conf_noexist(dc))
			fprintf(fp, ":noexist");
		fprintf(fp, ":%s\n", get_disk_conf_path(dc));
	}
	i = 0;
	SHAREFS_CONF_FOREACH(sc, conf) {
		snprintf(buf, sizeof(buf), "sharefs%d", i++);
                fprintf(fp, "%18s = %s%s=%s\n", buf,
		    (is_sharefs_conf_readonly(sc)) ? "readonly:" : "",
		    get_sharefs_conf_name(sc), get_sharefs_conf_path(sc));
	}
	i = 0;
	ISO_CONF_FOREACH(ic, conf) {
		snprintf(buf, sizeof(buf), "iso%d", i++);
		fprintf(fp, "%18s = %s", buf, get_iso_conf_type(ic));
		if (is_iso_conf_noexist(ic))
			fprintf(fp, ":noexist");
		fprintf(fp, ":%s\n", get_iso_conf_path(ic));
	}
	i = 0;
	NET_CONF_FOREACH(nc, conf) {
		p = get_net_conf_bridge(nc) ? get_net_conf_bridge(nc) :
			get_net_conf_vale(nc);
		snprintf(buf, sizeof(buf), "net%d", i++);
                fprintf(fp, nfmt, buf, is_net_conf_wol(nc) ? "wol," : "",
		    get_net_conf_mac(nc) ? get_net_conf_mac(nc) : "",
		    get_net_conf_mac(nc) ? "," : "",
		    get_net_conf_type(nc), p);
	}
	i = 0;
	HDA_CONF_FOREACH(hc, conf) {
		snprintf(buf, sizeof(buf), "hda%d", i++);
                if (*get_hda_conf_play_dev(hc) == '\0' &&
                    *get_hda_conf_rec_dev(hc) == '\0')
			continue;
		fprintf(fp, hdr, buf);
		if (*get_hda_conf_play_dev(hc) != '\0')
			fprintf(fp, "%s", get_hda_conf_play_dev(hc));
		if (*get_hda_conf_rec_dev(hc) != '\0')
			fprintf(fp, ":%s", get_hda_conf_rec_dev(hc));
		fprintf(fp, "\n");
	}
	if (is_fbuf_enable(conf)) {
		int width, height;
		get_fbuf_res(conf, &width, &height);
		fprintf(fp, "%18s = %s:%d, %dx%d, %s, %s\n", "graphics",
		    get_fbuf_ipaddr(conf), get_fbuf_port(conf),
		    width, height, get_fbuf_vgaconf(conf),
		    is_fbuf_wait(conf) ? "wait" : "nowait");
		fprintf(fp, fmt, "xhci_mouse", bool_str[is_mouse(conf)]);
		fprintf(fp, fmt, "keymap", get_keymap(conf));
	}
	fflush(fp);
	return 0;
}

static int
test_prestart(struct vm *vm, nvlist_t *conf __unused)
{
	struct vm_conf *c = vm_get_conf(vm);
	fprintf(out, "%s: prestart\n", get_name(c));
	dump_vm_conf(c, out);
	return 0;
}

static int
test_poststop(struct vm *vm __unused, nvlist_t *conf __unused)
{
	struct vm_conf *c = vm_get_conf(vm);
	fprintf(out, "%s: poststop\n", get_name(c));
	return 0;
}

PLUGIN_DESC plugin_desc = {
	.version = PLUGIN_VERSION,
	.name = "test",
	.initialize = test_initialize,
	.finalize =  test_finalize,
	.on_status_change = test_status_change,
	.parse_config = test_parse_config,
	.method = NULL,
	.on_reload_config = test_reload_config,
	.loader_method = NULL,
	.prestart = test_prestart,
	.poststop = test_poststop,
};
