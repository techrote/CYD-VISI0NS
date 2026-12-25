"""Plot closed, strictly analyzed batching captures; verify their evidence hashes."""
from __future__ import annotations
import hashlib
import json
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D
import numpy as np

HERE=Path(__file__).resolve().parent
SCENES=(("stormglass-v2l","Lantern"),("stormglass-v2m","Amber"),("stormglass-v2n-interleaved","Breakwater"))
OFF="#b45e18"
ON="#176b80"
DEADLINE="#a8424a"

def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def require(condition,message):
    if not condition:raise ValueError(message)

def load_capture(name,profile,cohorts,samples):
    folder=HERE/name
    analysis=json.loads((folder/"analysis.json").read_text(encoding="utf8"))
    require(analysis.get("outcome")=="TIMING_AND_NATIVE_EVIDENCE_VALID","strict completed analysis required")
    require((analysis.get("profile"),analysis.get("cohorts"),analysis.get("samples"))==(profile,cohorts,samples),"analysis profile/count mismatch")
    require(digest(folder/"results.json")==analysis.get("results_sha256"),"results bytes differ from strict analysis")
    require(digest(folder/"uart.jsonl")==analysis.get("uart_sha256"),"raw UART bytes differ from strict analysis")
    # Trace retains its original pending-native capture label. The separate
    # strict analysis above is its completed native/timing qualification.
    results=json.loads((folder/"results.json").read_text(encoding="utf8"))
    require(results.get("outcome") in ("MEASURED","CAPTURED_PENDING_NATIVE"),"capture is not closed")
    require(not results.get("invalid_attempts"),"invalid capture attempts are present")
    require(len(results.get("cohorts",[]))==cohorts,"saved cohort count mismatch")
    return analysis

def selected_group(analysis,scene,batch,steps=None,cap=0):
    rows=[g for g in analysis["groups"] if g["scene"]==scene and g["batch_updates"] is batch and
          g["cap_fps"]==cap and (steps is None or g["bench_steps"]==steps)]
    require(len(rows)==1,"missing/duplicate plotted group")
    row=rows[0]
    require(row["samples"]==192,"each plotted group must contain two 96-present repeats")
    for field,value in (("preset",0),("transport","window"),("parallel",1),("compute",1),("pipeline",16),
                        ("param_x",.5),("param_y",.5),("horizon_row",-1),("prepare_before_wait",True)):
        require(row.get(field)==value,"plotted settings differ: "+field)
    return row

def style_axis(ax):
    ax.set_axisbelow(True)
    ax.grid(axis="y",color="#dce2e7",linewidth=.8)
    for name in ("top","right"):ax.spines[name].set_visible(False)
    for name in ("left","bottom"):ax.spines[name].set_color("#aeb8c2")
    ax.tick_params(colors="#34424f",labelsize=10)

def footer(fig,text,y,size=10):
    return fig.text(.085,y,text,ha="left",va="center",fontsize=size,color="#465563")

def check_layout(fig,footers,legend):
    fig.canvas.draw();renderer=fig.canvas.get_renderer()
    width,height=fig.canvas.get_width_height()
    visible=list(fig.texts)+[legend]
    boxes=[obj.get_window_extent(renderer) for obj in visible]
    for box in boxes:
        require(box.x0>=3 and box.y0>=3 and box.x1<=width-3 and box.y1<=height-3,"figure label extends outside canvas")
    for i,box in enumerate(boxes):
        for other in boxes[i+1:]:require(not box.overlaps(other),"figure labels overlap")
    for text in fig.texts:
        box=text.get_window_extent(renderer)
        for ax in fig.axes:require(not box.overlaps(ax.get_tightbbox(renderer)),"figure text overlaps plot labels")

def save(fig,path,title,analysis):
    fig.savefig(path,dpi=180,facecolor="white",metadata={
        "Title":title,"Description":"Firmware timing, not optical refresh. Strict analysis and raw/results hashes validated.",
        "Source":"results_sha256="+analysis["results_sha256"]+"; uart_sha256="+analysis["uart_sha256"]})
    plt.close(fig)

def plot_fixed(analysis):
    fig,axes=plt.subplots(1,3,figsize=(12.6,6.4),dpi=180,sharey=True)
    fig.subplots_adjust(left=.085,right=.975,bottom=.30,top=.74,wspace=.105)
    fig.suptitle("Fixed workload: complete interval versus simulation steps",x=.5,y=.965,fontsize=17,fontweight="bold",color="#1e2d3a")
    fig.text(.5,.905,"Full-frame P50 firmware interval · 192 samples per point · lower is better",ha="center",fontsize=11,color="#465563")
    handles=[]
    for ax,(scene,title) in zip(axes,SCENES):
        style_axis(ax);ax.set_title(title+(" (interleaved)" if scene.endswith("interleaved") else ""),fontsize=13,fontweight="bold",pad=12,color="#1e2d3a")
        for batch,color,label,marker in ((False,OFF,"Batching off","o"),(True,ON,"Batching on","D")):
            values=[selected_group(analysis,scene,batch,n)["interval_p50_us"]/1000 for n in range(1,5)]
            line,=ax.plot(range(1,5),values,color=color,label=label,linewidth=2.25,marker=marker,
                          markersize=7.5 if not batch else 5.5,markerfacecolor="white" if not batch else color,markeredgewidth=1.6)
            if ax is axes[0]:handles.append(line)
            ax.annotate(f"{values[-1]:.1f} ms",(4,values[-1]),xytext=(-5,-18 if batch else 10),textcoords="offset points",
                        ha="right",fontsize=9.5,color=color,fontweight="bold")
        ax.axhline(1000/12,color=DEADLINE,linestyle=(0,(5,4)),linewidth=1.25)
        ax.set_xlim(.8,4.2);ax.set_xticks([1,2,3,4]);ax.set_ylim(0,130);ax.set_yticks(range(0,121,20))
    handles.append(Line2D([],[],color=DEADLINE,linestyle=(0,(5,4)),linewidth=1.25,label="12 FPS deadline (83.3 ms)"))
    legend=fig.legend(handles=handles,loc="upper center",bbox_to_anchor=(.5,.858),ncol=3,frameon=False,fontsize=10)
    fig.supylabel("Complete interval P50 (ms)",x=.022,y=.52,fontsize=11,color="#34424f")
    fig.supxlabel("Fixed simulation steps before each presentation (N)",y=.215,fontsize=11,color="#34424f")
    notes=[footer(fig,"Each point pools two 96-present cohorts after 30 warmup presents; off/on receive identical contexts at the same N.",.17),
           footer(fig,"Native 320×240 · 16-row window · preparation and workers on · cap 0 · preset 0 · params (0.5, 0.5) · horizon auto.",.115),
           footer(fig,"Complete firmware intervals from UART evidence; panel scanout and optical refresh are not measured.",.06)]
    check_layout(fig,notes,legend)
    path=HERE/"fixed-abba-001/interval-by-steps.png"
    save(fig,path,"Fixed-work batching: complete P50 interval versus N",analysis)
    return path

def plot_trace(analysis):
    fig,ax=plt.subplots(figsize=(12.6,7.1),dpi=180)
    fig.subplots_adjust(left=.085,right=.975,bottom=.44,top=.79)
    fig.suptitle("Ordinary playback: firmware throughput with batching",x=.5,y=.965,fontsize=17,fontweight="bold",color="#1e2d3a")
    fig.text(.5,.91,"Cap 0 · two repeats per mode · 192 timed presents per bar",ha="center",fontsize=11,color="#465563")
    x=np.arange(3,dtype=float);width=.29
    for batch,color,label,offset in ((False,OFF,"Batching off",-width/2),(True,ON,"Batching on",width/2)):
        values=[selected_group(analysis,scene,batch)["average_fps"] for scene,_ in SCENES]
        bars=ax.bar(x+offset,values,width*.92,color=color,label=label,zorder=3)
        for bar,value in zip(bars,values):ax.text(bar.get_x()+bar.get_width()/2,value+.42,f"{value:.2f}",ha="center",va="bottom",fontsize=11,fontweight="bold",color=color)
    style_axis(ax);ax.set_xlim(-.6,2.6);ax.set_ylim(0,30);ax.set_yticks(range(0,31,5))
    ax.set_ylabel("Average firmware FPS",fontsize=11,color="#34424f")
    ax.set_xticks(x,["Lantern","Amber","Breakwater\n(interleaved)"]);ax.tick_params(axis="x",labelsize=11,pad=9)
    legend=fig.legend(*ax.get_legend_handles_labels(),loc="upper center",bbox_to_anchor=(.5,.865),ncol=2,frameon=False,fontsize=10)
    notes=[fig.text(.53,.345,"Discarded simulation time per 96-present cohort (off → on)",ha="center",va="center",fontsize=10.5,fontweight="bold",color="#34424f")]
    for index,(scene,_) in enumerate(SCENES):
        counters=[]
        for batch in (False,True):
            rows=[r for r in analysis["trace_counters"] if r["scene"]==scene and r["cap_fps"]==0 and r["batch_updates"] is batch]
            require(len(rows)==2,"trace counters need two repeats per mode")
            pairs={(r["measured_dropped_steps"],r["measured_clamped_simulation_us"]) for r in rows}
            require(len(pairs)==1,"repeat counters differ; label their range instead of a single value")
            counters.append(next(iter(pairs)))
        center=fig.transFigure.inverted().transform(ax.transData.transform((index,0)))[0]
        notes.append(fig.text(center,.300,f"Dropped steps: {counters[0][0]} → {counters[1][0]}",ha="center",va="center",fontsize=10.5,color="#34424f"))
        seconds=lambda value:"0 s" if value==0 else f"{value/1e6:.3f} s"
        notes.append(fig.text(center,.262,f"Clamped time: {seconds(counters[0][1])} → {seconds(counters[1][1])}",ha="center",va="center",fontsize=10.5,color="#34424f"))
    notes.extend([footer(fig,"Average FPS = presented frames / total recorded interval. Bars pool 192 samples from two 96-present repeats.",.173),
        footer(fig,"Ordinary modes use different steps per present and finish at different camera states; each has its own native oracle.",.115),
        footer(fig,"Firmware render/submit/transfer timing from UART evidence; panel scanout and optical refresh are not measured.",.06)])
    check_layout(fig,notes,legend)
    path=HERE/"trace-abba-001/ordinary-throughput.png"
    save(fig,path,"Ordinary cap-0 playback: total-time average firmware FPS",analysis)
    return path

def main():
    plt.rcParams.update({"font.family":"DejaVu Sans","figure.facecolor":"white","axes.facecolor":"white"})
    fixed=load_capture("fixed-abba-001","fixed",48,4608)
    trace=load_capture("trace-abba-001","trace",24,2304)
    require(fixed["package"]==trace["package"],"fixed and ordinary plots must use the same firmware package")
    outputs=[plot_fixed(fixed),plot_trace(trace)]
    print(json.dumps({"outcome":"PLOTS_WRITTEN_FROM_HASH_VERIFIED_COMPLETED_ANALYSES","outputs":[str(p) for p in outputs],
        "scope":"Firmware timing; not optical refresh. Figure2 uses cap-0 average_fps with192samples/bar."},indent=2))

if __name__=="__main__":main()
