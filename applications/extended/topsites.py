"""Offline start page. Only explicit navigation can contact a site."""

from html import escape
import math

SITES = [
    ("Apple", "https://www.apple.com/"),
    ("Wikipedia", "https://www.wikipedia.org/"),
    ("Debian", "https://www.debian.org/"),
    ("NASA", "https://www.nasa.gov/"),
    ("BBC News", "https://www.bbc.com/news"),
    ("OpenStreetMap", "https://www.openstreetmap.org/"),
    ("YouTube", "https://www.youtube.com/"),
    ("KDE", "https://kde.org/"),
    ("Internet Archive", "https://archive.org/"),
    ("WebKit", "https://webkit.org/"),
    ("Flickr", "https://www.flickr.com/"),
    ("Google", "https://www.google.com/"),
    ("GitHub", "https://github.com/"),
    ("Python", "https://www.python.org/"),
    ("Linux", "https://www.kernel.org/"),
    ("GNU", "https://www.gnu.org/"),
    ("Mozilla", "https://www.mozilla.org/"),
    ("VLC", "https://www.videolan.org/"),
    ("GNOME", "https://www.gnome.org/"),
    ("Wikimedia", "https://www.wikimedia.org/"),
]


def drawing(name):
    """Small original illustrations for unvisited sites. No remote images."""

    def rect(x, y, w, h, c, r=0):
        return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{c}" rx="{r}"/>'

    def label(x, y, size, text, color="#222", family="sans-serif", align="start"):
        return (
            f'<text x="{x}" y="{y}" font-family="{family}" text-anchor="{align}" '
            f'font-size="{size}" fill="{color}">{escape(text)}</text>'
        )

    def center(y, size, text, color="#222", family="sans-serif"):
        return label(200, y, size, text, color, family, "middle")

    def lines(x, y, n, w):
        return "".join(rect(x, y + i * 7, w - (i * 37 % (w // 3)), 3, "#b5bac0") for i in range(n))

    def photo(x, y, w, h, i):
        # Distinct miniature landscapes for the local, unvisited page illustrations.
        colors = [
            ("#164973", "#ffcd82", "#425075"),
            ("#b96a63", "#ffda83", "#582840"),
            ("#10517c", "#b4edfa", "#134256"),
            ("#253d5c", "#eeb792", "#324864"),
            ("#222858", "#a65fa3", "#2b2142"),
            ("#7a8da3", "#f6edc5", "#445a42"),
        ]
        sky, light, land = colors[i % 6]
        key = f"scene{x}_{y}_{w}_{i}"
        out = f"""<svg x="{x}" y="{y}" width="{w}" height="{h}" viewBox="0 0 120 75" preserveAspectRatio="none">
        <defs><linearGradient id="{key}" x2="0" y2="1"><stop stop-color="{sky}"/><stop offset=".69" stop-color="{light}"/><stop offset="1" stop-color="{sky}"/></linearGradient></defs>
        <rect width="120" height="75" fill="url(#{key})"/>
        <circle cx="{22+i%5*15}" cy="{27+i%3*4}" r="{5+i%4}" fill="#fff8dc"/>"""
        if i % 3 == 1:
            for j in range(18):
                ht = 4 + (j * 23 + i * 19) % 29
                out += rect(j * 7, 55 - ht, 8, ht, land)
                for window in range(ht // 5):
                    out += rect(j * 7 + 2, 57 - ht + window * 5, 2, 1, light)
        else:
            for k in range(3):
                points = " ".join(
                    f"{j*3},{42+7*k+(12-k*3)*math.sin(j*.25+i+k*3)+3*math.sin(j*1.71+k)}"
                    for j in range(41)
                )
                out += f'<polygon fill="{land}" opacity="{.4+k*.25}" points="0,62 {points} 120,62"/>'
        out += f'<rect y="55" width="120" height="22" fill="url(#{key})" opacity=".75"/>'
        for k in range(20):
            out += rect((k * 27 + i * 13) % 105, 56 + k % 17, 5 + k % 13, 0.45, light)
        return out + "</svg>"

    art = rect(0, 0, 400, 260, "#fff")
    if name == "Apple":
        art += rect(14, 6, 372, 18, "url(#metal)", 3) + center(
            18, 9, "Mac       iPod       iPhone       Store       Support", "#fff"
        )
        art += center(54, 24, "MacBook Pro") + center(69, 10, "The notebook family.")
        art += rect(96, 81, 208, 121, "#16191d", 6) + rect(103, 88, 194, 107, "url(#sky)")
        art += '<path fill="#ffc1fe" opacity=".4" d="M103 88q120 94 194 27v26Q154 201 103 88"/>'
        art += rect(71, 202, 258, 9, "url(#metal)", 5)
        for i, title in enumerate(["iMac", "iPod", "iPhone", "Mac mini"]):
            art += rect(i * 98 + 6, 222, 94, 38, "#e8eaed", 3) + label(i * 98 + 24, 241, 11, title)
    elif name == "Wikipedia":
        art += center(34, 25, "WIKIPEDIA", "#111", "serif") + center(
            48, 11, "The Free Encyclopedia", "#111", "serif"
        )
        art += '<circle cx="200" cy="128" r="55" fill="url(#globe)"/>'
        for i, character in enumerate("ΩWあ文ЖÅΣΛא"):
            art += label(170 + i % 3 * 23, 112 + i // 3 * 23, 17, character, "#505050", "serif")
        for i, language in enumerate(
            [
                "English",
                "Deutsch",
                "Français",
                "Italiano",
                "Español",
                "日本語",
                "Русский",
                "Polski",
                "中文",
                "Português",
            ]
        ):
            x = 73 + 205 * (i % 2) + int(13 * math.cos(i * 0.7))
            art += label(x, 78 + 28 * (i // 2), 11, language, "#225baa") + rect(
                x, 83 + 28 * (i // 2), 47, 3, "#bbb"
            )
        art += (
            rect(90, 223, 220, 16, "#ccc")
            + rect(91, 224, 196, 14, "white")
            + rect(289, 223, 21, 16, "#347bc6")
        )
    elif name == "NASA":
        art += rect(0, 0, 400, 260, "#050b17")
        for i in range(90):
            art += rect((i * 97) % 400, (i * i * 7) % 260, 1.5, 1.5, "white")
        art += '<circle cx="303" cy="180" r="138" fill="url(#earth)"/><circle cx="35" cy="30" r="18" fill="#1354aa"/>'
        art += (
            label(19, 34, 11, "NASA", "white")
            + label(18, 131, 29, "Explore", "white")
            + label(18, 158, 23, "our universe", "white")
        )
        art += rect(18, 178, 61, 16, "#d94226", 2) + label(27, 189, 9, "Discover", "white")
    elif name == "Google":
        for i, c in enumerate("Google"):
            art += label(
                [110, 151, 182, 212, 242, 256][i],
                113,
                54,
                c,
                ["#3469db", "#da3434", "#e7af1a", "#3469db", "#219948", "#da3434"][i],
                "serif",
            )
        art += rect(54, 136, 292, 17, "#aaa") + rect(55, 137, 290, 15, "white")
        art += (
            rect(111, 163, 80, 18, "#ddd", 2)
            + rect(199, 163, 93, 18, "#ddd", 2)
            + center(175, 9, "Google Search      I'm Feeling Lucky")
        )
    elif name == "OpenStreetMap":
        art += rect(0, 0, 400, 260, "#dfebcb")
        for j in range(12):
            for k in range(17):
                if (j + 3 * k) % 11:
                    art += rect(k * 24, j * 23, 22, 21, "#f0e9d6")
        art += '<path d="M-20 10Q85 203 205 146T413 215" fill="none" stroke="#88bfdf" stroke-width="28"/>'
        for j in range(8):
            art += f'<path d="M{j*62-50} 0L{j*11+140} 107L{450-j*69} 272" stroke="#f4b564" stroke-width="4" fill="none"/>'
        art += (
            rect(0, 0, 400, 26, "white")
            + label(10, 18, 14, name, "#35854c")
            + rect(7, 34, 119, 24, "white", 4)
            + label(13, 50, 10, "Search")
        )
        art += center(104, 16, "London")
    elif name in ("KDE", "WebKit"):
        art += rect(0, 0, 400, 34, "#f6f8fb") + label(14, 23, 17, name, "#1667ab")
        art += rect(0, 34, 400, 152, "url(#blue)")
        art += center(75, 23, "Plasma Desktop" if name == "KDE" else "A fast, open web engine", "white")
        art += (
            rect(102, 89, 196, 109, "#303744", 6)
            + photo(109, 96, 182, 95, 4)
            + rect(84, 198, 232, 5, "#abb5bd", 2)
        )
        art += lines(66, 222, 4, 280)
    elif name == "Internet Archive":
        art += rect(0, 0, 400, 26, "#252525") + center(19, 14, name.upper(), "#eee", "serif")
        art += center(58, 17, "Wayback Machine", "#973324", "serif") + rect(69, 68, 262, 16, "#ede7df", 4)
        for i in range(8):
            art += rect(15 + 47 * i, 99, 32, 33, ["#df7549", "#569dc7", "#7c9871", "#9c7ba4"][i % 4], 6)
        for i in range(6):
            art += rect(
                10 + i * 65,
                153,
                55,
                75,
                ["#3f4756", "#963940", "#c8ad6c", "#284552", "#678653", "#cdb992"][i],
                2,
            )
            art += label(
                14 + i * 65,
                178,
                9,
                ["HISTORY", "ART", "SCIENCE", "AUDIO", "BOOKS", "TEXTS"][i],
                "white",
                "serif",
            )
            art += lines(8 + i * 65, 237, 2, 57)
    elif name in ("Flickr", "YouTube"):
        art += rect(0, 0, 400, 32, "#262626" if name == "Flickr" else "#eee") + label(
            11, 23, 18, name, "#fff" if name == "Flickr" else "#c0201c"
        )
        art += rect(112, 8, 221, 16, "white", 2) + rect(337, 8, 39, 16, "#5c8cca", 2)
        for i in range(9):
            x, y = 8 + i % 3 * 130, 39 + i // 3 * 75
            art += photo(x, y, 124, 69 if name == "Flickr" else 50, i * 5)
            if name == "YouTube":
                art += lines(x, y + 53, 2, 115)
    else:
        color = {"BBC News": "#aa1019", "Debian": "#b21142", "Python": "#38567a"}.get(name, "#304657")
        art += rect(0, 0, 400, 35, color) + label(13, 25, 21, name, "white", "serif")
        art += rect(0, 35, 400, 16, "#e0e4e8") + label(
            13, 46, 9, "Home      Explore      Community      About      Search"
        )
        art += label(
            12,
            78,
            19,
            "The universal operating system" if name == "Debian" else name + "   Latest updates",
            "#252a31",
            "serif",
        )
        art += (
            photo(12, 89, 174, 102, 1 if name == "BBC News" else 4)
            + lines(193, 90, 15, 106)
            + lines(310, 90, 22, 80)
        )
        art += lines(12, 202, 6, 286)
    return f'<svg viewBox="0 0 400 260" preserveAspectRatio="none">{art}</svg>'


PAGE = """<!doctype html><meta charset=utf-8>
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; img-src data:; style-src 'unsafe-inline'; script-src 'unsafe-inline'">
<title>Top Sites</title>
<style>
*{box-sizing:border-box}body{margin:0;height:100vh;width:100vw;background-repeat:no-repeat;overflow:hidden;color:white;font:13px sans-serif;
background:radial-gradient(ellipse 72% 80% at 50% 46%,#495262 0%,#2a323f 44%,#11151d 78%,#06080c)}
#wall{position:absolute;inset:9% 5% 19%;display:grid;gap:2.8vh 1.7vw}
article{min-width:0;min-height:0;position:relative;transform:var(--tilt);transition:transform .17s}
article:hover,article:focus-within{z-index:10;transform:var(--tilt) scale(1.05)}
a{display:block;height:100%;overflow:hidden;border:1px solid #a4adbb;background:white;
box-shadow:0 2px 8px #000c,0 0 0 1px #12151b;position:relative}
.mirror{position:absolute;top:calc(100% + 4px);width:100%;height:100%;transform:scaleY(-1);
pointer-events:none;mask-image:linear-gradient(transparent 54%,#0006);-webkit-mask-image:linear-gradient(transparent 54%,#0006)}
.mirror svg{display:block;width:100%;height:100%}
article.last{z-index:1}
article.last:hover{z-index:10}
a:after{content:'';position:absolute;inset:0;background:linear-gradient(156deg,#ffffff1f 0 38%,transparent 38.3%)}
a:hover,a:focus{outline:2px solid #9acdfc}
a>svg,img{display:block;width:100%;height:100%;object-fit:cover;object-position:top}
footer{position:fixed;bottom:0;left:0;right:0;height:42px;display:flex;align-items:center;padding:0 14px;gap:6px;
background:linear-gradient(transparent,#08090eb5)}
#caption{position:absolute;left:24%;right:24%;text-align:center;text-shadow:0 1px 2px #000;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
button,input{font:12px sans-serif;border:1px solid #777f89;border-radius:5px;box-shadow:0 1px 2px #0009;
color:white;background:linear-gradient(#646971,#393d43);padding:3px 14px;text-shadow:0 -1px #171819}
button{cursor:pointer}button:hover,button.on{background:linear-gradient(#9aa6b6,#55616f)}
input{width:177px;border-radius:15px;background:#fff;color:#171717;text-shadow:none;padding:3px 10px}
input::placeholder{color:#707070}
#tools{margin-left:auto}#tools button{margin-left:-1px;border-radius:0}
#tools button:first-child{border-radius:4px 0 0 4px}#tools button:last-child{border-radius:0 4px 4px 0}
#empty{position:absolute;inset:42% 0;text-align:center;color:#dae0e8;font-size:18px}
@media(prefers-reduced-motion:reduce){article{transition:none}}
</style>
<svg width="0" height="0"><defs>
<linearGradient id="metal" x2="0" y2="1"><stop stop-color="#a2a5a9"/><stop offset="1" stop-color="#55585c"/></linearGradient>
<radialGradient id="sky"><stop stop-color="#ecb6e0"/><stop offset=".45" stop-color="#763b90"/><stop offset="1" stop-color="#211d56"/></radialGradient>
<radialGradient id="globe" cx=".3" cy=".35" r=".7"><stop stop-color="white"/><stop offset=".75" stop-color="#c6c9cc"/><stop offset="1" stop-color="#717880"/></radialGradient>
<radialGradient id="earth" cx=".18" cy=".22"><stop stop-color="#eafaff"/><stop offset=".29" stop-color="#6db4e5"/><stop offset=".68" stop-color="#18468f"/><stop offset="1" stop-color="#030919"/></radialGradient>
<linearGradient id="blue" x2="1" y2="1"><stop stop-color="#1d55a4"/><stop offset="1" stop-color="#45c7e6"/></linearGradient>
</defs></svg>
<main id="wall"></main><div id="empty" hidden>No matching pages</div>
<footer><button id="edit">Edit</button><span id="caption"></span><div id="tools">
<input id="search" type="search" placeholder="Search History" aria-label="Search History"></div></footer>
<script>
const wall=document.querySelector('#wall'), search=document.querySelector('#search'), edit=document.querySelector('#edit'),
caption=document.querySelector('#caption'), tools=document.querySelector('#tools'), empty=document.querySelector('#empty');
let size=12;
function draw(){
 const history=search.value.trim().toLowerCase(), items=Array.from(document.querySelector(history?'#history':'#sites').content.children);
 const list=items.filter(e=>e.lastElementChild.textContent.toLowerCase().includes(history)).slice(0,size);
 wall.replaceChildren();empty.hidden=list.length!==0;
 const cols=size==6?3:size==12?4:5, rows=size/cols;
 wall.style.gridTemplateColumns='repeat('+cols+',1fr)';wall.style.gridTemplateRows='repeat('+rows+',1fr)';
 list.forEach((node,i)=>{
  const cell=node.cloneNode(true), t=(i%cols-(cols-1)/2)/((cols-1)/2);
  // Software WebKit can omit 3D transforms. Project each row using affine 2D transforms.
  const row=(Math.floor(i/cols)-(rows-1)/2)/((rows-1)/2);
  const bend=8*t*t-3;
  cell.style.setProperty('--tilt','translateY('+(bend*row)+'%) skewY('+(t*row*5.4)+'deg) scaleY('+(1+bend/100)+')');
  if(i>=size-cols){
   const reflection=document.createElement('div');
   reflection.className='mirror';reflection.setAttribute('aria-hidden','true');
   reflection.append(cell.querySelector('a').firstElementChild.cloneNode(true));
   cell.prepend(reflection);
  }
  cell.classList.toggle('last',i>=size-cols);
  cell.onmouseenter=cell.onfocusin=()=>caption.textContent=cell.lastElementChild.textContent;
  cell.onmouseleave=cell.onfocusout=()=>caption.textContent='';
  wall.append(cell);
 });
}
search.oninput=draw;
edit.onclick=()=>{
 const entering=edit.textContent==='Edit';
 edit.textContent=entering?'Done':'Edit';
 tools.replaceChildren();
 if(!entering){tools.append(search);return}
 search.value='';draw();
 for(const [label,count] of [['Small',20],['Medium',12],['Large',6]]){
  const b=document.createElement('button');b.textContent=label;b.classList.toggle('on',count===size);
  b.onclick=()=>{size=count;for(const x of tools.children)x.classList.toggle('on',x===b);draw()};
  tools.append(b);
 }
};
window.onload=draw;
</script>"""


def page(books, history, snapshots):
    def tiles(entries):
        seen = set()
        for name, url in entries:
            if url in seen or not url.startswith(("http://", "https://", "file:///")):
                continue
            seen.add(url)
            text = escape(name[:100])
            thumb = snapshots.get(url)
            picture = f'<img src="data:image/png;base64,{thumb}" alt="">' if thumb else drawing(name[:24])
            yield (
                f'<article><a href="{escape(url)}" aria-label="{text}">{picture}</a>'
                f"<span hidden>{text}   —   {escape(url)}</span></article>"
            )
            if len(seen) == 20:
                break

    return (
        PAGE
        + '<template id="sites">'
        + "".join(tiles(books + history + SITES))
        + '</template><template id="history">'
        + "".join(tiles(history))
        + "</template>"
    )
