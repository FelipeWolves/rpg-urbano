#requires -Version 7.3
param([Parameter(Mandatory)][ValidatePattern('^lab-\d{8}-\d{6}$')][string]$Lab,[switch]$Completa,[datetime]$Desde)
$ErrorActionPreference='Stop'
$dir=Join-Path $PSScriptRoot "../../build/qa-p2/pve08/$Lab"
$report=Get-Content "$dir/retorno.json" -Raw | ConvertFrom-Json
if($report.scope -ne 'Somente teste interno' -or $report.failed.Count -or
   $report.sha256 -ne (Get-Content "$dir/origem.sha256" -Raw).Trim()){throw 'Confira o laboratório antes de prosseguir.'}
$out=if($Completa){"$dir/marcha-completa"}else{"$dir/marcha"}
$counts=[ordered]@{}
$caption=if($Completa){'Todas as poses dos clipes'}else{'9 poses por movimento'}
$durations=[ordered]@{}
foreach($label in 'Idle','Start','Run','Stop','WalkStart','Walk','WalkStop'){
    $seconds=[double]$report.clips.$label.seconds
    if(![double]::IsFinite($seconds) -or $seconds -le 0){throw "Duração inválida em $label"}
    $durations[$label]=$seconds
    $count=if($Completa){[int]$report.clips.$label.poses}elseif($label -eq 'Idle'){1}else{9}
    if($count -lt 1 -or $count -gt 500){throw 'Número de poses inválido'}
    $counts[$label]=$count
    for($i=0;$i -lt $count;$i++){
        foreach($v in 0..2){
            $file=Get-Item -LiteralPath "$out/$label-$i-$v.png"
            if(!$file.Length -or ($Desde -and $file.LastWriteTime -lt $Desde)){throw "Captura vazia em $label"}
        }
    }
}
$html=@"
<!doctype html><html lang="pt-BR"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Jackky · Inspeção de movimento</title>
<style>
*{box-sizing:border-box}body{margin:0 auto;padding:2vw;max-width:1650px;background:#0b1221;color:#e6edf9;font:16px system-ui}
header,footer{color:#a4bace;font-size:14px}h1{font-size:24px;font-weight:500;margin:8px 0 18px}
section{display:flex;flex-wrap:wrap;gap:8px;align-items:center}button,select{background:#16263c;border:1px solid #40516a;color:inherit;border-radius:8px;font:inherit;padding:10px;min-height:48px;cursor:pointer}
button:hover,button[aria-pressed=true]{color:#5ee3f4;border-color:#5ee3f4}
main{display:flex;gap:4px;margin:14px 0}figure{margin:0;flex:1;min-width:0;background:black;position:relative}
img{width:100%;display:block}figcaption{position:absolute;top:5px;left:8px;color:#adddeb;font-size:13px}
input{width:100%;accent-color:#49daeb;height:36px;cursor:pointer}output{color:#f6c26a}footer{margin-top:16px}
@media(max-width:680px){main{flex-wrap:wrap}figure:first-child{flex-basis:100%}}
</style>
<header>LOBO · ATLAS / ENSAIO INTERNO · $Lab</header>
<h1>Jackky · Inspeção de movimento</h1>
<section id="clips"></section>
<main></main>
<section><button id="play">Reproduzir</button><button id="prev">← Anterior</button><button id="next">Próxima →</button>
<select aria-label="Velocidade" id="speed"><option value="1">1×</option><option value=".5">0,5×</option><option value=".25">0,25×</option></select>
<label><input type="checkbox" id="loop" style="width:auto;height:auto"> Repetir clipe</label>
<output id="info"></output></section>
<input type="range" min="0" max="54" value="0" id="seek" aria-label="Pose na sequência">
<footer>Capturas sincronizadas · $caption · sem interpolação. Repouso mantido por 1 s para leitura. Confira a fluidez no Editor. Espaço para pausar e setas para avançar ou voltar.</footer>
<script>
const counts=$($counts|ConvertTo-Json -Compress);
const durations=$($durations|ConvertTo-Json -Compress);
const labels=['Repouso','Saída','Corrida','Frenagem','Início do passo','Caminhada','Parada'];
const by=id=>document.getElementById(id), frames=[],buttons=[],images=[];
let pos=0, playing=false, raf=0, start=0, total=0;
for(const [k,clip] of Object.keys(durations).entries()){
 const begin=frames.length, btn=document.createElement('button');
 btn.textContent=labels[k];btn.onclick=()=>jump(begin);buttons.push(btn);by('clips').append(btn);
 const count=counts[clip], duration=k?durations[clip]:1;
 for(let i=0;i<count;i++){
  frames.push({clip,k,i,begin,count,time:total+(k?duration*Math.max(0,i-.5)/(count-1):0)});
 }
 total+=duration;
}
by('seek').max=frames.length-1;
for(const [v,name] of ['Frente','Perfil A','Perfil B'].entries()){
 const fig=document.createElement('figure'),cap=document.createElement('figcaption'),img=new Image();
 cap.textContent=name;img.alt=name;img.onerror=()=>{pause();by('info').textContent='Falha ao abrir captura'};
 images.push(img);fig.append(img,cap);document.querySelector('main').append(fig);
}
function draw(){
 const f=frames[pos];by('seek').value=pos;
 images.forEach((im,v)=>im.src=f.clip+'-'+f.i+'-'+v+'.png');
 buttons.forEach((b,k)=>b.setAttribute('aria-pressed',String(k===f.k)));
 by('info').textContent=f.clip+' · pose '+(f.i+1)+' de '+f.count;
}
function pause(){cancelAnimationFrame(raf);playing=false;by('play').textContent='Reproduzir'}
function jump(n){pause();pos=(n+frames.length)%frames.length;draw()}
function tick(now){
 if(!playing)return;
 const f=frames[pos], first=by('loop').checked?f.begin:0, last=by('loop').checked?f.begin+f.count:frames.length;
 const a=frames[first].time,b=frames[last]?.time??total;
 const t=a+((now-start)*Number(by('speed').value)/1000-a)%(b-a);
 let n=first;while(n+1<last&&frames[n+1].time<=t)n++;
 if(n!==pos){pos=n;draw()}raf=requestAnimationFrame(tick);
}
function toggle(){
 if(playing){pause();return}
 playing=true;by('play').textContent='Pausar';start=performance.now()-frames[pos].time*1000/Number(by('speed').value);raf=requestAnimationFrame(tick)
}
by('play').onclick=toggle;by('prev').onclick=()=>jump(pos-1);by('next').onclick=()=>jump(pos+1);
by('loop').onchange=pause;by('speed').onchange=pause;by('seek').oninput=e=>jump(Number(e.target.value));
document.onkeydown=e=>{if(e.target.matches('select,input,button'))return;
 if(['Space','ArrowLeft','ArrowRight'].includes(e.code)){e.preventDefault();if(e.code==='Space')toggle();else jump(pos+(e.code==='ArrowLeft'?-1:1))}};
draw();
</script></html>
"@
Set-Content -LiteralPath "$out/previa.html" -Value $html -Encoding utf8
(Resolve-Path "$out/previa.html").Path
