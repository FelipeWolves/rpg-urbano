import sys
from pathlib import Path
import unreal as u
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).parent))
from exportar_poses import exportar

out=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve().parents[2]/"build/qa-p2/pve08"
out.mkdir(parents=True,exist_ok=True)
for folder,tag,clips in [
    ("Elenco/IgorMestico","IgorLivre",["AN_Igor_Saudacao"]),
    ("Ensaios/Kouryshuu","Kouryshuu",["AN_Garra","AN_Repouso"])]:
    base="/Game/Characters/"+folder+"/"
    exportar(out,tag,u.load_asset(base+"SK_"+tag),base,clips)
print("CONTATOS_OK")
