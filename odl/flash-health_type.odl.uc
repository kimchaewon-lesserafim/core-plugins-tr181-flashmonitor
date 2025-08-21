{% import * as fs from 'fs'; %}
%populate {
    object Hardware.FlashDevice {
        {% for (let dev in fs.lsdir("/sys/class/block/")) : -%} 
            {% let type_path = "/sys/class/block/" + dev + "/device/type"; %}
            {% let version = "Unknown"; %}
            {% if (fs.access(type_path, "f")): %}
                {% let fh = fs.open(type_path, "r"); %}
                {% let content = fh.read(5); %}
                {% fh.close(); %}
                {% if (content != null): %}
                    {% if (match(dev, regexp("mmcblk[0-9]+")) != null && match(content, regexp("MMC")) != null): %}
                        {% let rev_path = "/sys/class/block/" + dev + "/device/rev"; %}
                        {% if (fs.access(rev_path, "f")): %}
                            {% let rev_fh = fs.open(rev_path, "r"); %}
                            {% let rev_raw = rev_fh.read(10); %}
                            {% rev_fh.close(); %}
                            {% let rev_match = match(rev_raw, regexp("0x[0-9a-fA-F]+")); %}
                            {% let rev = rev_match[0]; %}
                            {% if (rev == "0x05" || rev == "0x5"): %}
                                {% version = "v4.41"; %}
                            {% elif (rev == "0x06" || rev == "0x6"): %}
                                {% version = "v4.5"; %}
                            {% elif (rev == "0x07" || rev == "0x7"): %}
                                {% version = "v5.0"; %}
                            {% elif (rev == "0x08" || rev == "0x8"): %}
                                {% version = "v5.1"; %}
                            {% endif %}
                        {% endif %}
                        instance add(Alias="cpe-rootflash") {
                            parameter FlashType = "eMMC";
                            parameter Name = "eMMC";
                            parameter Path = "/dev/{{ dev }}";
                            parameter Version = "{{ version }}";
                        }
                    {% elif (match(dev, regexp("mtdblock[0-9]+")) != null && match(content, regexp("NAND")) != null): %}
                        instance add(Alias="cpe-rootflash") {
                            parameter FlashType = "NAND";
                            parameter Name = "NAND";
                            parameter Path = "/dev/{{ dev }}";
                        }
                    {% endif %}
                {% endif %}
            {% endif %}
        {% endfor -%}
    }
}
