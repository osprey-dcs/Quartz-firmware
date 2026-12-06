reset_target {all} [get_files *.bd]
reset_target {all} [get_files *.srcs/sources_1/ip/*/*.xci]

upgrade_ip [get_ips]

validate_ip -verbose [get_ips]

generate_target -force -verbose {all} [get_files *.bd]
generate_target -force -verbose {all} [get_files *.srcs/sources_1/ip/*/*.xci]

reset_run [get_runs *_synth_1]
