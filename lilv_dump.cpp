#include <lilv/lilv.h>
#include <lv2/core/lv2.h>
#include <cstdio>
#include <cstring>

static const char* URI_LV2_INPUT_PORT = "http://lv2plug.in/ns/lv2core#InputPort";
static const char* URI_LV2_CONTROL_PORT = "http://lv2plug.in/ns/lv2core#ControlPort";
static const char* URI_LV2_AUDIO_PORT = "http://lv2plug.in/ns/lv2core#AudioPort";

struct LV2_Parameter {
    float def, min, max;
    const char* symbol;
    const char* name;
    float value;
    int index = -1;

    void setValue(float value) { this->value = value; }
    float getValue() { return value; }
    void setIndex(int idx) { index = idx; }
};


int main(int argc, char** argv) {
    const char* bundle_path = argc > 1 ? argv[1] : "";
    const char* plugin_uri  = argc > 2 ? argv[2] : "";
//     std::printf("struct LV2_Parameter {\n\
//     float def, min, max;\n\
//     const char* symbol;\n\
//     const char* name;\n\
//     float value;\n\
//     void setValue(float value) { this->value = value; }\n\
//     float getValue() { return value; }\n\
// };\n");

    LilvWorld* world = lilv_world_new();
    LilvNode* bundle = lilv_new_file_uri(world, nullptr, bundle_path);
    lilv_world_load_bundle(world, bundle);
    lilv_world_load_specifications(world);
    lilv_world_load_plugin_classes(world);
    lilv_node_free(bundle);

    const LilvPlugins* plugins = lilv_world_get_all_plugins(world);
    LilvNode* uri = lilv_new_uri(world, plugin_uri);
    const LilvPlugin* plugin = lilv_plugins_get_by_uri(plugins, uri);
    lilv_node_free(uri);
    if (!plugin) {
        std::printf("plugin not found: %s\n", plugin_uri);
        lilv_world_free(world);
        return 1;
    }

    LilvNode* input = lilv_new_uri(world, URI_LV2_INPUT_PORT);
    LilvNode* control = lilv_new_uri(world, URI_LV2_CONTROL_PORT);
    LilvNode* audio = lilv_new_uri(world, URI_LV2_AUDIO_PORT);

    const uint32_t n = lilv_plugin_get_num_ports(plugin);
    int control_ports = 0;
    if (n) {
        for (uint32_t i = 0; i < n; ++i) {
            const LilvPort* port = lilv_plugin_get_port_by_index(plugin, i);
            const bool is_ctrl = lilv_port_is_a(plugin, port, control);
            if (is_ctrl) {
                control_ports++;
            }    
        }
    }
    if (control_ports) {
        std::printf("int plugin_parameters_count = %d;\n", control_ports);
        std::printf("LV2_Parameter plugin_parameters[%d] = {\n", control_ports);
        for (uint32_t i = 0; i < n; ++i) {
            const LilvPort* port = lilv_plugin_get_port_by_index(plugin, i);
            const LilvNode* sym = lilv_port_get_symbol(plugin, port);
            LilvNode* name = lilv_port_get_name(plugin, port);
            LilvNode *def = nullptr, *min = nullptr, *max = nullptr;
            lilv_port_get_range(plugin, port, &def, &min, &max);

            const bool is_in = lilv_port_is_a(plugin, port, input);
            const bool is_ctrl = lilv_port_is_a(plugin, port, control);
            const bool is_audio = lilv_port_is_a(plugin, port, audio);

            // std::printf("Port %u: symbol=%s name=%s type=%s%s%s",
                        // i, lilv_node_as_string(sym),
                        // name ? lilv_node_as_string(name) : "(null)",
                        // is_ctrl ? "control " : "", is_audio ? "audio " : "",
                        // is_in ? "input" : "output");
            if (min && max && def) {
                // std::printf(" range=[%g, %g] default=%g",
                            // lilv_node_as_float(min), lilv_node_as_float(max), lilv_node_as_float(def));
            }
            // std::printf("\n");
            if (is_ctrl) {
                auto p = LV2_Parameter{lilv_node_as_float(def), lilv_node_as_float(min), lilv_node_as_float(max), lilv_node_as_string(sym), lilv_node_as_string(name)};
                std::printf("\tLV2_Parameter{%f, %f, %f, \"%s\", \"%s\"},\n", lilv_node_as_float(def), lilv_node_as_float(min), lilv_node_as_float(max), lilv_node_as_string(sym), lilv_node_as_string(name));
            }

            // Look up by symbol, like the host portMap feature does.
            const LilvPort* by_sym = lilv_plugin_get_port_by_symbol(plugin, sym);
            // std::printf("  by_symbol index=%u\n", lilv_port_get_index(plugin, by_sym));

            lilv_node_free(name);
            lilv_node_free(def);
            lilv_node_free(min);
            lilv_node_free(max);
        }
        if (n) {
            std::printf("};\n");
        }
    }

    lilv_node_free(input);
    lilv_node_free(control);
    lilv_node_free(audio);
    lilv_world_free(world);
    return 0;
}
