"""Export the open Blender scene as individual, named 3MF meshes."""
from pathlib import Path
from xml.sax.saxutils import quoteattr
from zipfile import ZipFile, ZIP_DEFLATED

import bpy

target = Path(bpy.data.filepath).with_suffix(".3mf")
graph = bpy.context.evaluated_depsgraph_get()
objects = [obj for obj in bpy.context.scene.objects if obj.type == "MESH"]
# The icon has no physical scale. Use a 100 mm wide plate in CAD.
scale = 25
with ZipFile(target, "w", ZIP_DEFLATED) as package:
    package.writestr("[Content_Types].xml", """<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>
<Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/>
</Types>""")
    package.writestr("_rels/.rels", """<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">
<Relationship Target="/3D/3dmodel.model" Id="rel0" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/>
</Relationships>""")
    with package.open("3D/3dmodel.model", "w") as stream:
        def write(xml):
            stream.write(xml.encode("utf-8"))

        write('<model unit="millimeter" xml:lang="en-US" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02"><resources>')
        materials = list(dict.fromkeys(obj.active_material for obj in objects))
        write('<basematerials id="1">')
        for mat in materials:
            rgb = mat.diffuse_color[:3]
            if mat.name in ("Signal", "Limit"):
                rgb = next(n for n in mat.node_tree.nodes if n.type == "VALTORGB").color_ramp.elements[1].color[:3]
            def srgb(v):
                return round(255 * (12.92 * v if v <= .0031308 else 1.055 * v ** (1 / 2.4) - .055))
            color = "".join(f"{srgb(v):02X}" for v in rgb)
            write(f'<base name={quoteattr(mat.name)} displaycolor="#{color}"/>')
        write('</basematerials>')
        for index, obj in enumerate(objects, 2):
            evaluated = obj.evaluated_get(graph)
            mesh = evaluated.to_mesh()
            mesh.calc_loop_triangles()
            material = materials.index(obj.active_material)
            write(f'<object id="{index}" type="model" name={quoteattr(obj.name)} pid="1" pindex="{material}"><mesh><vertices>')
            for vertex in mesh.vertices:
                x, y, z = (evaluated.matrix_world @ vertex.co) * scale
                write(f'<vertex x="{x:.7f}" y="{y:.7f}" z="{z:.7f}"/>')
            write('</vertices><triangles>')
            for triangle in mesh.loop_triangles:
                a, b, c = triangle.vertices
                write(f'<triangle v1="{a}" v2="{b}" v3="{c}"/>')
            write('</triangles></mesh></object>')
            evaluated.to_mesh_clear()
        write('</resources><build>')
        for index in range(2, len(objects) + 2):
            write(f'<item objectid="{index}"/>')
        write('</build></model>')
print(f"Exported {len(objects)} parts to {target.name}")
