"""Material sombreado de las mallas anatómicas y experimentales."""
import unreal as u
ml=u.MaterialEditingLibrary
el=u.EditorAssetLibrary
pp=u.MaterialProperty
el.make_directory('/Game/Astra')
def construir(nombre,alfa=1):
    ruta='/Game/Astra/'+nombre
    m=u.load_asset(ruta) if el.does_asset_exist(ruta) else u.AssetToolsHelpers.get_asset_tools().create_asset(nombre,'/Game/Astra',u.Material,u.MaterialFactoryNew())
    ml.delete_all_material_expressions(m)
    m.set_editor_property('two_sided',True)
    if alfa!=1:m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
    def exp(tipo,x,y):return ml.create_material_expression(m,getattr(u,'MaterialExpression'+tipo),x,y)
    def constante(val,y):
        c=exp('Constant',-260,y);c.set_editor_property('r',val);return c
    color=exp('VertexColor',-530,-320)
    ml.connect_material_property(color,'',pp.MP_BASE_COLOR)
    c=exp('Multiply',-260,100)
    ml.connect_material_expressions(color,'',c,'A')
    c.set_editor_property('const_b',.115 if alfa==1 else .74)
    ml.connect_material_property(c,'',pp.MP_EMISSIVE_COLOR)
    ml.connect_material_property(constante(.39,-110),'',pp.MP_ROUGHNESS)
    ml.connect_material_property(constante(.32,0),'',pp.MP_SPECULAR)
    if alfa!=1:ml.connect_material_property(constante(alfa,350),'',pp.MP_OPACITY)
    ml.recompile_material(m)
    print('material',nombre,el.save_loaded_asset(m,False))
construir('M_Tejido')
construir('M_Membrana',.22)

