// Compile a text AndroidManifest.xml into Android binary XML (AXML).
//
// Replaces aapt2 for NOAH's APK, so it can be built where aapt2 does not run
// (ARM64 Linux). Supports elements and attributes, no text nodes, and
// references to framework resources plus @drawable/noah.

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Set;
import java.util.TreeSet;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.io.FileInputStream;
import javax.xml.stream.XMLInputFactory;
import javax.xml.stream.XMLStreamConstants;
import javax.xml.stream.XMLStreamReader;

public class Axml {
    static final String ANDROID_NS = "http://schemas.android.com/apk/res/android";

    static final int RES_XML_TYPE = 0x0003;
    static final int RES_STRING_POOL_TYPE = 0x0001;
    static final int RES_XML_RESOURCE_MAP_TYPE = 0x0180;
    static final int RES_XML_START_NAMESPACE_TYPE = 0x0100;
    static final int RES_XML_END_NAMESPACE_TYPE = 0x0101;
    static final int RES_XML_START_ELEMENT_TYPE = 0x0102;
    static final int RES_XML_END_ELEMENT_TYPE = 0x0103;

    static final int TYPE_REFERENCE = 0x01;
    static final int TYPE_STRING = 0x03;
    static final int TYPE_INT_DEC = 0x10;
    static final int TYPE_INT_HEX = 0x11;
    static final int TYPE_INT_BOOLEAN = 0x12;

    static final long NO_INDEX = 0xFFFFFFFFL;

    static final Set<String> INT_ATTRS = Set.of("versionCode", "minSdkVersion", "targetSdkVersion", "maxSdkVersion");
    static final Map<String, String[]> ENUM_ATTRS = Map.of(
        "launchMode", new String[] {"android.content.pm.ActivityInfo", "LAUNCH_"},
        "screenOrientation", new String[] {"android.content.pm.ActivityInfo", "SCREEN_ORIENTATION_"},
        "installLocation", new String[] {"android.content.pm.PackageInfo", "INSTALL_LOCATION_"}
    );
    static final Map<String, String[]> FLAG_ATTRS = Map.of(
        "configChanges", new String[] {"android.content.pm.ActivityInfo", "CONFIG_"}
    );

    static void die(String msg) {
        System.err.println("axml: " + msg);
        System.exit(1);
    }

    static class Javap {
        final String javap;
        final String jar;
        final Map<String, Map<String, Long>> cache = new HashMap<>();

        Javap(String javap, String jar) {
            this.javap = javap;
            this.jar = jar;
        }

        Map<String, Long> constants(String cls) throws Exception {
            Map<String, Long> got = cache.get(cls);
            if (got != null) return got;
            Process p = new ProcessBuilder(javap, "-classpath", jar, "-constants", cls)
                .redirectErrorStream(true).start();
            String out = new String(p.getInputStream().readAllBytes(), StandardCharsets.UTF_8);
            if (p.waitFor() != 0) {
                System.err.print(out);
                die("javap failed for " + cls);
            }
            got = new HashMap<>();
            Matcher m = Pattern.compile("static final int (\\w+) = (-?\\d+);").matcher(out);
            while (m.find()) got.put(m.group(1), Long.parseLong(m.group(2)));
            cache.put(cls, got);
            return got;
        }

        long attrId(String name) throws Exception {
            Map<String, Long> ids = constants("android.R$attr");
            if (!ids.containsKey(name)) die("unknown attribute android:" + name);
            return ids.get(name);
        }

        long resourceId(String rtype, String name) throws Exception {
            Map<String, Long> ids = constants("android.R$" + rtype);
            String key = name.replace(".", "_");
            if (!ids.containsKey(key)) die("unknown resource @android:" + rtype + "/" + name);
            return ids.get(key);
        }
    }

    static String snake(String name) {
        return name.replaceAll("(?<!^)(?=[A-Z])", "_").toUpperCase();
    }

    static class StringPool {
        final List<String> strings = new ArrayList<>();
        final Map<String, Integer> index = new HashMap<>();

        int add(String s) {
            Integer i = index.get(s);
            if (i != null) return i;
            i = strings.size();
            index.put(s, i);
            strings.add(s);
            return i;
        }

        byte[] encode() {
            ByteArrayOutputStream data = new ByteArrayOutputStream();
            int[] offsets = new int[strings.size()];
            for (int i = 0; i < strings.size(); i++) {
                offsets[i] = data.size();
                byte[] units = strings.get(i).getBytes(StandardCharsets.UTF_16LE);
                int n = units.length / 2;
                if (n > 0x7FFF) die("string too long");
                u16(data, n);
                data.writeBytes(units);
                u16(data, 0);
            }
            while (data.size() % 4 != 0) data.write(0);
            int headerSize = 28;
            int stringsStart = headerSize + 4 * offsets.length;
            int size = stringsStart + data.size();
            ByteArrayOutputStream out = new ByteArrayOutputStream();
            u16(out, RES_STRING_POOL_TYPE);
            u16(out, headerSize);
            u32(out, size);
            u32(out, strings.size());
            u32(out, 0);
            u32(out, 0);
            u32(out, stringsStart);
            u32(out, 0);
            for (int o : offsets) u32(out, o);
            out.writeBytes(data.toByteArray());
            return out.toByteArray();
        }
    }

    static void u16(ByteArrayOutputStream o, long v) {
        o.write((int) (v & 0xFF));
        o.write((int) ((v >> 8) & 0xFF));
    }

    static void u32(ByteArrayOutputStream o, long v) {
        o.write((int) (v & 0xFF));
        o.write((int) ((v >> 8) & 0xFF));
        o.write((int) ((v >> 16) & 0xFF));
        o.write((int) ((v >> 24) & 0xFF));
    }

    static class Value {
        long rawIdx;
        int dtype;
        long data;
    }

    static Value encodeValue(Javap jp, StringPool pool, String local, String raw) throws Exception {
        Value v = new Value();
        if (raw.startsWith("@android:")) {
            String rest = raw.substring("@android:".length());
            int slash = rest.indexOf('/');
            String rtype = slash < 0 ? rest : rest.substring(0, slash);
            String name = slash < 0 ? "" : rest.substring(slash + 1);
            v.rawIdx = NO_INDEX;
            v.dtype = TYPE_REFERENCE;
            v.data = jp.resourceId(rtype, name);
            return v;
        }
        if (raw.equals("@drawable/noah")) {
            v.rawIdx = NO_INDEX;
            v.dtype = TYPE_REFERENCE;
            v.data = 0x7F020000L;
            return v;
        }
        if (raw.startsWith("@")) die("only framework references are supported: " + raw);
        if (ENUM_ATTRS.containsKey(local)) {
            String[] spec = ENUM_ATTRS.get(local);
            Map<String, Long> consts = jp.constants(spec[0]);
            String key = spec[1] + snake(raw);
            if (!consts.containsKey(key)) die("unknown value '" + raw + "' for android:" + local);
            v.rawIdx = NO_INDEX;
            v.dtype = TYPE_INT_DEC;
            v.data = consts.get(key) & 0xFFFFFFFFL;
            return v;
        }
        if (FLAG_ATTRS.containsKey(local)) {
            String[] spec = FLAG_ATTRS.get(local);
            Map<String, Long> consts = jp.constants(spec[0]);
            long bits = 0;
            for (String flag : raw.split("\\|", -1)) {
                String key = spec[1] + snake(flag.strip());
                if (!consts.containsKey(key)) die("unknown flag '" + flag + "' for android:" + local);
                bits |= consts.get(key);
            }
            v.rawIdx = NO_INDEX;
            v.dtype = TYPE_INT_HEX;
            v.data = bits & 0xFFFFFFFFL;
            return v;
        }
        if (raw.equals("true") || raw.equals("false")) {
            v.rawIdx = NO_INDEX;
            v.dtype = TYPE_INT_BOOLEAN;
            v.data = raw.equals("true") ? 0xFFFFFFFFL : 0;
            return v;
        }
        if (raw.matches("0x[0-9a-fA-F]+")) {
            v.rawIdx = NO_INDEX;
            v.dtype = TYPE_INT_HEX;
            v.data = Long.parseLong(raw.substring(2), 16) & 0xFFFFFFFFL;
            return v;
        }
        if (INT_ATTRS.contains(local)) {
            v.rawIdx = NO_INDEX;
            v.dtype = TYPE_INT_DEC;
            v.data = Long.parseLong(raw) & 0xFFFFFFFFL;
            return v;
        }
        int idx = pool.add(raw);
        v.rawIdx = idx;
        v.dtype = TYPE_STRING;
        v.data = idx;
        return v;
    }

    static class Attr {
        long resid;
        long ns;
        int nameIdx;
        long rawIdx;
        int dtype;
        long data;
        String local;
    }

    static class Compiler {
        final Javap jp;
        final StringPool pool = new StringPool();
        final ByteArrayOutputStream body = new ByteArrayOutputStream();
        int line = 1;
        int uriIdx;

        Compiler(Javap jp) { this.jp = jp; }

        void nodeHeader(int ctype, int size) {
            line += 1;
            u16(body, ctype);
            u16(body, 16);
            u32(body, size);
            u32(body, line);
            u32(body, NO_INDEX);
        }

        void emit(El el) throws Exception {
            if (el.ns != null && !el.ns.isEmpty())
                die("namespaced element " + el.name + " not supported");
            String tag = el.name;
            int nameIdx = pool.add(tag);
            List<Attr> attrs = new ArrayList<>();
            for (String[] a : el.attrs) {
                String nsUri = a[0];
                String local = a[1];
                String raw = a[2];
                Attr at = new Attr();
                at.local = local;
                if (ANDROID_NS.equals(nsUri)) {
                    at.ns = uriIdx;
                    at.resid = jp.attrId(local);
                } else if (nsUri != null && !nsUri.isEmpty()) {
                    die("unsupported namespace in " + a[3]);
                } else {
                    at.ns = NO_INDEX;
                    at.resid = 0;
                }
                Value v = encodeValue(jp, pool, local, raw);
                at.nameIdx = pool.add(local);
                at.rawIdx = v.rawIdx;
                at.dtype = v.dtype;
                at.data = v.data;
                attrs.add(at);
            }
            attrs.sort((x, y) -> {
                int c = Long.compare(x.resid, y.resid);
                return c != 0 ? c : Integer.compare(x.nameIdx, y.nameIdx);
            });
            ByteArrayOutputStream attrBytes = new ByteArrayOutputStream();
            for (Attr at : attrs) {
                u32(attrBytes, at.ns);
                u32(attrBytes, at.nameIdx);
                u32(attrBytes, at.rawIdx);
                u16(attrBytes, 8);
                attrBytes.write(0);
                attrBytes.write(at.dtype);
                u32(attrBytes, at.data);
            }
            ByteArrayOutputStream ext = new ByteArrayOutputStream();
            u32(ext, NO_INDEX);
            u32(ext, nameIdx);
            u16(ext, 20);
            u16(ext, 20);
            u16(ext, attrs.size());
            u16(ext, 0);
            u16(ext, 0);
            u16(ext, 0);
            nodeHeader(RES_XML_START_ELEMENT_TYPE, 16 + ext.size() + attrBytes.size());
            body.writeBytes(ext.toByteArray());
            body.writeBytes(attrBytes.toByteArray());
            for (El c : el.children) emit(c);
            nodeHeader(RES_XML_END_ELEMENT_TYPE, 24);
            u32(body, NO_INDEX);
            u32(body, nameIdx);
        }
    }

    static byte[] compile(String src, Javap jp) throws Exception {
        El root = parse(src);

        TreeSet<String> attrNames = new TreeSet<>();
        collect(root, attrNames);
        List<String> resAttrs = new ArrayList<>(attrNames);
        Map<String, Long> ids = new HashMap<>();
        for (String n : resAttrs) ids.put(n, jp.attrId(n));
        resAttrs.sort((a, b) -> Long.compare(ids.get(a), ids.get(b)));

        Compiler c = new Compiler(jp);
        for (String name : resAttrs) c.pool.add(name);
        int prefixIdx = c.pool.add("android");
        c.uriIdx = c.pool.add(ANDROID_NS);

        c.nodeHeader(RES_XML_START_NAMESPACE_TYPE, 24);
        u32(c.body, prefixIdx);
        u32(c.body, c.uriIdx);
        c.emit(root);
        c.nodeHeader(RES_XML_END_NAMESPACE_TYPE, 24);
        u32(c.body, prefixIdx);
        u32(c.body, c.uriIdx);

        byte[] poolBytes = c.pool.encode();
        ByteArrayOutputStream resmap = new ByteArrayOutputStream();
        u16(resmap, RES_XML_RESOURCE_MAP_TYPE);
        u16(resmap, 8);
        u32(resmap, 8 + 4 * resAttrs.size());
        for (String n : resAttrs) u32(resmap, ids.get(n));

        int total = 8 + poolBytes.length + resmap.size() + c.body.size();
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        u16(out, RES_XML_TYPE);
        u16(out, 8);
        u32(out, total);
        out.writeBytes(poolBytes);
        out.writeBytes(resmap.toByteArray());
        out.writeBytes(c.body.toByteArray());
        return out.toByteArray();
    }

    static class El {
        String ns;
        String name;
        final List<String[]> attrs = new ArrayList<>();
        final List<El> children = new ArrayList<>();
    }

    static El parse(String src) throws Exception {
        XMLInputFactory f = XMLInputFactory.newInstance();
        f.setProperty(XMLInputFactory.IS_NAMESPACE_AWARE, true);
        El root = null;
        List<El> stack = new ArrayList<>();
        try (FileInputStream in = new FileInputStream(src)) {
            XMLStreamReader r = f.createXMLStreamReader(in);
            while (r.hasNext()) {
                int ev = r.next();
                if (ev == XMLStreamConstants.START_ELEMENT) {
                    El el = new El();
                    el.ns = r.getNamespaceURI();
                    el.name = r.getLocalName();
                    for (int i = 0; i < r.getAttributeCount(); i++) {
                        el.attrs.add(new String[] {
                            r.getAttributeNamespace(i),
                            r.getAttributeLocalName(i),
                            r.getAttributeValue(i),
                            r.getAttributeLocalName(i)
                        });
                    }
                    if (stack.isEmpty()) root = el;
                    else stack.get(stack.size() - 1).children.add(el);
                    stack.add(el);
                } else if (ev == XMLStreamConstants.END_ELEMENT) {
                    stack.remove(stack.size() - 1);
                }
            }
        }
        if (root == null) die("empty manifest");
        return root;
    }

    static void collect(El el, Set<String> names) {
        for (String[] a : el.attrs) {
            if (ANDROID_NS.equals(a[0])) names.add(a[1]);
        }
        for (El ch : el.children) collect(ch, names);
    }

    public static void main(String[] args) throws Exception {
        String jar = null, javap = "javap", src = null, dst = null;
        List<String> pos = new ArrayList<>();
        for (int i = 0; i < args.length; i++) {
            if (args[i].equals("--android-jar")) jar = args[++i];
            else if (args[i].equals("--javap")) javap = args[++i];
            else pos.add(args[i]);
        }
        if (jar == null || pos.size() != 2) {
            System.err.println("usage: Axml --android-jar android.jar [--javap javap] in.xml out.xml");
            System.exit(1);
        }
        src = pos.get(0);
        dst = pos.get(1);
        Files.write(Path.of(dst), compile(src, new Javap(javap, jar)));
    }
}
