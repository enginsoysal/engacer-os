// Convert canonical Git documentation into ordinary editable BrixCanvas articles.
import fs from 'node:fs';
import path from 'node:path';
import {execFileSync} from 'node:child_process';
import {fileURLToPath} from 'node:url';
import {marked} from '../public/vendor/marked.esm.js';
import {canonicalPublicUrl,articleBranding} from './branding.mjs';
import {portal,portalGroups,sourcePath as sourcePathForArchive} from './portal.mjs';
import {documentRevision} from './provenance.mjs';
import {stageRelease11,stageRelease12,stageRelease13,stageRelease14,releaseLabel} from './releases11.mjs';
import {releaseGroups,documentationRef,assertPostBounds,stabilityWarning13} from './downloads.mjs';

const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'../..');
const git=(...args)=>execFileSync('git',args,{cwd:root,encoding:'utf8',maxBuffer:8*1024*1024});
// The original storage article is independently edited. Keep its URL intact.
export const slugFor=p=>p==='docs/milestones/2612-14-5.md'?'docs-milestones-2612-14-5-reference':
 'docs-'+p.replace(/\.md$/i,'').replace(/^docs\//,'').toLowerCase().replace(/[^a-z0-9]+/g,'-').replace(/^-|-$/g,'');
const GH='https://github.com/enginsoysal/engacer-os';
const SITE='https://engaceros.brixcanvas.com';
const escape=s=>String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const categoryFor=p=>p.startsWith('docs/')?(Object.hasOwn(categoryNames,p.split('/')[1])?p.split('/')[1]:'project'):p.startsWith('evidence/')?'evidence':p.startsWith('tools/')?'developer':p.startsWith('website/')?'website':'project';
const categoryNames={handbook:'User handbook',architecture:'Architecture',milestones:'Milestones',releases:'Release guides',roadmap:'Roadmap & status',evidence:'Test evidence',developer:'Developer guides',website:'Website maintenance',project:'Project guides',downloads:'Downloads'};

export function build(output){
 const publisherRef=git('rev-parse','HEAD').trim(),requested=documentationRef(process.env);
 if(requested!=='HEAD'){try{git('cat-file','-e',requested+'^{commit}');}catch{git('fetch','--depth=1','origin',requested);}}
 const ref=git('rev-parse',requested+'^{commit}').trim();
 if(git('rev-parse','--is-shallow-repository').trim()!=='false')throw Error('Full Git history is required for document provenance');
 const allPaths=git('ls-tree','-r','--name-only',ref).trim().split('\n'),allPathsSet=new Set(allPaths),paths=allPaths.filter(p=>p.endsWith('.md'));
 const revisions=new Map();const revisionFor=p=>{if(!revisions.has(p))revisions.set(p,documentRevision(p,ref,git));return revisions.get(p);};
 const pathsSet=new Set(paths),slugs=new Set(),posts=[];
 const titleFor=(p,text)=>text.match(/^#\s+(.+)$/m)?.[1]||p.split('/').pop();
 const link=(href,source,image=false)=>{
   if(/^https?:\/\//i.test(href)||/^mailto:/i.test(href))return canonicalPublicUrl(href);
   if(href.startsWith('//')||/^[a-z][a-z0-9+.-]*:/i.test(href))return '#';
   const u=new URL(href,`https://source.local/${source}`),p=decodeURIComponent(u.pathname.slice(1));
   if(!image&&pathsSet.has(p)&&!u.hash)return `${SITE}/blog/${slugFor(p)}`;
   const targetRef=allPathsSet.has(p)?revisionFor(p).commit:ref;
   // Images and source anchors follow their own current bytes, even when the referring document is unchanged.
   return image?`https://raw.githubusercontent.com/enginsoysal/engacer-os/${targetRef}/${p}`:`${GH}/blob/${targetRef}/${p}${u.hash}`;
 };
 for(const p of paths){
   const revision=revisionFor(p),documentRef=revision.commit;
   const text=git('show',`${ref}:${p}`),identity=articleBranding(p,titleFor(p,text)),title=identity.title,slug=slugFor(p);
   if(slugs.has(slug))throw Error(`Documentation slug collision: ${slug}`);slugs.add(slug);
   const tokens=marked.lexer(text);
   marked.walkTokens(tokens,t=>{if(t.type==='link'||t.type==='image')t.href=link(t.href,p,t.type==='image')});
   const blocks=[];
   const add=(type,props)=>blocks.push({id:`${slug}-${blocks.length+1}`,type,props});
   add('richtext',{html:`<p><strong>Canonical source:</strong> <a href="${GH}/blob/${documentRef}/${p}">${escape(p)}</a> · commit ${documentRef.slice(0,7)} · <a href="${SITE}/blog/documentation">All guides</a></p>`,size:14});
   if(identity.historical)add('richtext',{html:`<p><strong>Historical documentation.</strong> The current product is Engacer OS. Older releases used the name Engine OS; their original screen labels, commands, filenames and test records below remain unchanged. <a href="${SITE}/blog/docs-handbook-index">Use the current handbook</a> for the latest release.</p>`,size:15});
   if(['third_party/bearssl-port/README.md','third_party/miniz-port/README.md','third_party/mozilla-ca/README.md'].includes(p))add('richtext',{html:'<p><strong>Pinned source documentation.</strong> The current project is Engacer OS. This source record is part of the accepted build identity; its earlier product names and original notices are preserved.</p>',size:15});
   for(const token of tokens){
     if(token.type==='space'||token.type==='def')continue;
     if(token.type==='heading'){
       if(token.depth===1&&token===tokens.find(t=>t.type==='heading'))continue;
       add('heading',{text:token.text.replace(/[*`]/g,''),level:Math.max(2,token.depth),size:token.depth<=2?30:23,color:'#152434',weight:700,padX:0,py:14});
     }else if(token.type==='code')add('code',{code:token.text,language:token.lang||'text'});
     else if(token.type==='hr')add('divider',{});
     else if(token.type==='paragraph'&&token.tokens?.length===1&&token.tokens[0].type==='image'){
       const t=token.tokens[0];add('image',{url:t.href,alt:t.text,naturalSize:true,radius:6});
     }else add('richtext',{html:marked.parser([token]),size:17});
   }
   const post={id:slug,slug,title,status:'published',bodyFormat:'brix',blocks,excerpt:`${categoryNames[categoryFor(p)]} — ${title}. Synced from the canonical Engacer OS repository.`,category:categoryFor(p),tags:['Engacer OS',categoryNames[categoryFor(p)]],author:'Engacer OS project',date:revision.date,featured:p==='docs/handbook/index.md',meta:[{key:'engine_source_path',value:p},{key:'engine_source_commit',value:documentRef}]};
   if(Buffer.byteLength(JSON.stringify(post))>240*1024||blocks.length>500){
     post.blocks=[blocks[0],{id:slug+'-full-source',type:'text',props:{
       text:'This document exceeds the website article limit. Open the canonical source above for the complete document and its evidence links.',size:17}}];
   }
   posts.push(post);
 }
 const releases=JSON.parse(execFileSync('gh',['api','repos/enginsoysal/engacer-os/releases?per_page=100'],{cwd:root,encoding:'utf8',maxBuffer:4*1024*1024})).filter(r=>!r.draft);
 // GitHub's release list can lag the latest-release endpoint after promotion.
 const latest=JSON.parse(execFileSync('gh',['api','repos/enginsoysal/engacer-os/releases/latest'],{cwd:root,encoding:'utf8'}));
 if(!latest.draft&&!latest.prerelease&&!releases.some(release=>release.tag_name===latest.tag_name))releases.unshift(latest);
 const downloads=[];const add=(type,props)=>downloads.push({id:`engine-downloads-${downloads.length+1}`,type,props});
 const generationSource=`<p>Generated from <a href="${GH}/tree/${ref}">canonical source commit ${ref.slice(0,7)}</a> and official GitHub release metadata.</p>`;
 add('richtext',{html:generationSource,size:14});
 const x11=latest.tag_name==='x11-tasks-preview'&&!latest.draft&&!latest.prerelease;
 const x12=latest.tag_name==='x12-dependencies-preview'&&!latest.draft&&!latest.prerelease;
 const x13=latest.tag_name==='x13-assistance-preview'&&!latest.draft&&!latest.prerelease;
 const x14=latest.tag_name==='x14-desktop-preview'&&!latest.draft&&!latest.prerelease;
 const x16=latest.tag_name==='x16-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x17=latest.tag_name==='x17-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x18=latest.tag_name==='x18-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x19=latest.tag_name==='x19-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x20=latest.tag_name==='x20-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x21=latest.tag_name==='x21-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x22=latest.tag_name==='x22-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x23=latest.tag_name==='x23-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x24=latest.tag_name==='x24-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x25=latest.tag_name==='x25-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x26=latest.tag_name==='x26-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x27=latest.tag_name==='x27-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x28=latest.tag_name==='x28-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x29=latest.tag_name==='x29-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x30=latest.tag_name==='x30-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x31=latest.tag_name==='x31-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x32=latest.tag_name==='x32-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x33=latest.tag_name==='x33-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x34=latest.tag_name==='x34-installer-preview'&&!latest.draft&&!latest.prerelease;
 const x35=latest.tag_name==='x35-installer-preview'&&!latest.draft&&!latest.prerelease;
 const preview=x11||x12||x13||x14||x16||x17||x18||x19||x20||x21||x22||x23||x24||x25||x26||x27||x28||x29||x30||x31||x32||x33||x34||x35;
 const dailyTag=preview?latest.tag_name:/^\d{4}\.\d{2}(?:\.\d+)?$/.test(latest.tag_name)&&!latest.draft&&!latest.prerelease?latest.tag_name:null;
 const dailyIso=dailyTag&&latest.assets.find(asset=>asset.name===(preview?"EngacerOS-M14LOCAL.iso":`EngacerOS-M14R${dailyTag.replaceAll('.','')}.iso`)&&asset.digest?.startsWith('sha256:'));
 const dailyUsb=dailyTag&&latest.assets.find(asset=>asset.name===(preview?"EngacerOS-M14LOCAL-usb.img":`EngacerOS-M14R${dailyTag.replaceAll(".","")}-usb.img`)&&asset.digest?.startsWith("sha256:"));
 const dailyGuide=x35?"docs/roadmap/x35.md":x34?"docs/roadmap/x34.md":x33?"docs/roadmap/x33.md":x32?"docs/roadmap/x32.md":x31?"docs/roadmap/x31.md":x30?"docs/roadmap/x30.md":x29?"docs/roadmap/x29.md":x28?"docs/roadmap/x28.md":x27?"docs/roadmap/x27.md":x26?"docs/roadmap/x26.md":x25?"docs/roadmap/x25.md":x24?"docs/roadmap/x24.md":x23?"docs/roadmap/x23.md":x22?"docs/roadmap/x22.md":x21?"docs/roadmap/x21.md":x20?"docs/roadmap/x20.md":x19?"docs/roadmap/x19.md":x18?"docs/roadmap/x18.md":x17?"docs/roadmap/x17.md":x16?"docs/roadmap/x16.md":x14?"docs/roadmap/x14.md":x13?"docs/roadmap/x13.md":x12?"docs/roadmap/x12.md":x11?"docs/roadmap/x11.md":dailyTag&&`docs/milestones/${dailyTag.replaceAll('.','-')}.md`;
 const daily=dailyIso&&pathsSet.has(dailyGuide);
 if(x35&&(!daily||dailyIso.digest!=='sha256:54f0274d54ae6159295758e8bc41541a100435703d215dfffda46ac77037322d'))throw Error('Missing X35 guide or different ISO');
 if(x34&&(!daily||dailyIso.digest!=='sha256:39c9257f2700fc41f23dce6488a1b335074a0ca810627ed998be7d64137c67c8'))throw Error('Missing X34 guide or different ISO');
 if(x33&&(!daily||dailyIso.digest!=='sha256:98bc6bc18a8ef4cfa33e2dd85edec9085f63f4db3b84997813507b6ef42f760b'))throw Error('Missing X33 guide or different ISO');
 if(x32&&(!daily||dailyIso.digest!=='sha256:b4e39ddd899bedddfe408cd793eb4a6c803cd75027eaa1e10f917b901cb2adcd'))throw Error('Missing X32 guide or different ISO');
 if(x31&&(!daily||dailyIso.digest!=='sha256:587f752a70f859cdc213334a14679ae34862e461900739d3dbfab570356f4ade'))throw Error('Missing X31 guide or different ISO');
 if(x30&&(!daily||dailyIso.digest!=='sha256:0d32b60ad00653cdf563b4b26f6a42e72916009d1658614eb010b9f84ae8d9b8'))throw Error('Missing X30 guide or different ISO');
 if(x29&&(!daily||dailyIso.digest!=='sha256:f0c9df56741363e27c6d3c050244ebcf71016992d5dc712e839a7bd63516d37b'))throw Error('Missing X29 guide or different ISO');
 if(x28&&(!daily||dailyIso.digest!=='sha256:faa81ea63c1e4b416af90079e50ff2ae68ecd514b0212029531ac213e77d6198'))throw Error('Missing X28 guide or different ISO');
 if(x27&&(!daily||dailyIso.digest!=='sha256:b9ffe9b949cb35ccc5e6725f613e8c78d1ba3528a956df98e1b5447b75e855ac'))throw Error('Missing X27 guide or different ISO');
 if(x26&&(!daily||dailyIso.digest!=='sha256:9506381132dfdec8d08fed85fe5cd788e7df80b8fdd4aaa5dd2e81747242812b'))throw Error('Missing X26 guide or different ISO');
 if(x25&&(!daily||dailyIso.digest!=='sha256:9750d1a4c9c2d390d91de893f58de7885b5aaecbbdf1fba2ff787bb0caa92993'))throw Error('Missing X25 guide or different ISO');
 if(x24&&(!daily||dailyIso.digest!=='sha256:2bc6deacbf471e8321c15229270bba0f910fafaae79581d435e1cc60caf1d997'))throw Error('Missing X24 guide or different ISO');
 if(x23&&(!daily||dailyIso.digest!=='sha256:5cd4833e0ba1f4770b718ffc6e9bc1b2d635b4916a072d24c9d5b2cd10cd21f7'))throw Error('Missing X23 guide or different ISO');
 if(x22&&(!daily||dailyIso.digest!=='sha256:47503c8e24048f7a71a3300603b4054aeef9843e6384cab34c4d3da1a712231c'))throw Error('Missing X22 guide or different ISO');
 if(x21&&(!daily||dailyIso.digest!=='sha256:4093e85db57f70a0f850abb4ab343036c8cf9ce043d57b6df64f85c0e0064cbf'))throw Error('Missing X21 guide or different ISO');
 if(x20&&(!daily||dailyIso.digest!=='sha256:9b8c9ff9b7792d885aeb07751f2ea0041e87d7e39765abfbc4f5a040e241891e'))throw Error('Missing X20 guide or different ISO');
 if(x19&&(!daily||dailyIso.digest!=='sha256:6bab443fb00fe4b75a68f94e1569f088cc3527a0c0172e6abefe2692b515a931'))throw Error('Missing X19 guide or different ISO');
 if(x18&&(!daily||dailyIso.digest!=='sha256:2ad31dd4180f2c31d7613fe1d76fe1c53af7b0286571834078e81ed91f73c361'))throw Error('Missing X18 guide or different ISO');
 if(x17&&(!daily||dailyIso.digest!=='sha256:12356cbc37f8145339b4bc2e8f9956369556b03f76e08be128faf7827a934ad5'))throw Error('Missing X17 guide or different ISO');
 if(x16&&(!daily||dailyIso.digest!=='sha256:a13f225b515b93b827b8236e66b70945f9996074a0719e50f024c407a759f194'))throw Error('Missing X16 guide or different ISO');
 if(x14&&(!daily||dailyIso.digest!=='sha256:8e7d1fac05fc799cee33e61e9562aa65ffac2f5f0d88c8e54675b62fd278f548'))throw Error('Missing X14 guide or different ISO');
 if(x13&&(!daily||dailyIso.digest!=='sha256:8b0b6eefba833d450648fcbc601321b8b49d135e0f9c849ddfbe0b30f3d974fb'))throw Error('Missing X13 guide or different ISO');
 if(x12&&(!daily||dailyIso.digest!=='sha256:56b2476b02d3b66efd5b5b415758d184a050df9602dbfafcde879340bf7923c9'))throw Error('Missing X12 guide or different ISO');
 if(x11&&(!daily||dailyIso.digest!=='sha256:4d5aca8f5ba0b1523e5128934c5903ed72bb8278a91a6971717469fa112f5158'))throw Error('Missing X11 guide or different ISO');
 if(daily){
   add('richtext',{html:`<p><strong>Current release: Engacer OS ${escape(x35?"X35":x34?"X34":x33?"X33":x32?"X32":x31?"X31":x30?"X30":x29?"X29":x28?"X28":x27?"X27":x26?"X26":x25?"X25":x24?"X24":x23?"X23":x22?"X22":x21?"X21":x20?"X20":x19?"X19":x18?"X18":x17?"X17":x16?"X16":x14?"X14":x13?"X13":x12?"X12":x11?"X11":dailyTag)}</strong> · <a href="${escape(dailyIso.browser_download_url)}">Download the official ISO</a>${dailyUsb?` · <a href="${escape(dailyUsb.browser_download_url)}">Download the raw USB image</a>`:""}</p><p><a href="${SITE}/blog/${slugFor(dailyGuide)}">Read the matching test scope and reproduction instructions</a>. Use a disposable test VM and verify the SHA-256 below.</p>`,size:17});
 }
 const stage=stageRelease14(releases)||stageRelease13(releases)||stageRelease12(releases)||stageRelease11(releases);
 if(!daily&&stage?.id.startsWith('M13')){
   const progress13=JSON.parse(git('show',`${ref}:docs/milestones/m13-progress.json`));
   const warning=stabilityWarning13(progress13);if(warning)add('richtext',{html:warning,size:17});
 }
 const current=stage?stage.id:releases.some(r=>r.tag_name==='m10-v0.10.0')?'M10':releases.some(r=>r.tag_name==='m92-v0.9.2')?'M92':releases.some(r=>r.tag_name==='m91-v0.9.1')?'M91':releases.some(r=>r.tag_name==='m9-v0.9.0')?'M9':releases.some(r=>r.tag_name==='m8-v0.8.0')?'M8':releases.some(r=>r.tag_name==='m75-v0.7.5')?'M75':releases.some(r=>r.tag_name==='m74-v0.7.4')?'M74':releases.some(r=>r.tag_name==='m73-v0.7.3')?'M73':releases.some(r=>r.tag_name==='m72-v0.7.2')?'M72':releases.some(r=>r.tag_name==='m71-v0.7.1')?'M71':releases.some(r=>r.tag_name==='m7-v0.7.0')?'M7':'M6';
 if(!daily&&stage)add('richtext',{html:stage.label==='M14.10'?'<p><strong>M14.10 native release:</strong> the same ISO was installed and cold-started in QEMU and VMware. Read the matching qualification for app isolation, MSI maintenance and native i386 helpers.</p>':stage.id.startsWith('M14')?'<p><strong>M14 native stage:</strong> read the matching bounded loader/runtime scope. The included 7-Zip console profile is separate from later general Windows GUI and reusable installer compatibility. Firefox download does not mean Firefox can run. Read the exact matching stage guide.</p>':stage.id.startsWith('M13')?'<p><strong>M13 stage delivery:</strong> use the exact ISO and VMware package with its matching stage tests and guide. Later M13 work, physical hardware and general Windows compatibility are separate qualification.</p>':stage.id.startsWith('M12')?'<p><strong>M12 stage delivery:</strong> use this exact ISO and VMware package with its matching native scope and release guide. Full final M12 controller/application regression is M12.18. Earlier M11 results do not qualify these new bytes.</p>':'<p><strong>Stage delivery:</strong> this download has the qualification recorded in its release guide. The complete M11 controller/application regression is M11.6. Earlier M10 results do not qualify these new bytes.</p>',size:17});
 if(!daily&&stage?.id.startsWith('M12')){
   const progress12=JSON.parse(git('show',`${ref}:docs/milestones/m12-progress.json`));
   for(const issue of progress12.known_issues||[])if(issue.status==='open')add('richtext',{html:`<p><strong>Retained observation (${escape(issue.observed_in)}):</strong> ${escape(issue.observation)} Read the matching release scope before testing.</p>`,size:16});
 }
 const currentLabel=x35?"X35":x34?"X34":x33?"X33":x32?"X32":x31?"X31":x30?"X30":x29?"X29":x28?"X28":x27?"X27":x26?"X26":x25?"X25":x24?"X24":x23?"X23":x22?"X22":x21?"X21":x20?"X20":x19?"X19":x18?"X18":x17?"X17":x16?"X16":x14?"X14":x13?"X13":x12?"X12":x11?"X11":daily?dailyTag:stage?stage.label:current==='M92'?'M9.2':current==='M91'?'M9.1':current==='M75'?'M7.5':current==='M74'?'M7.4':current==='M73'?'M7.3':current==='M72'?'M7.2':current==='M71'?'M7.1':current;
 const tag=daily?dailyTag:stage?stage.tag:current==='M10'?'m10-v0.10.0':current==='M92'?'m92-v0.9.2':current==='M91'?'m91-v0.9.1':current==='M9'?'m9-v0.9.0':current==='M8'?'m8-v0.8.0':current==='M75'?'m75-v0.7.5':current==='M74'?'m74-v0.7.4':current==='M73'?'m73-v0.7.3':current==='M72'?'m72-v0.7.2':current==='M71'?'m71-v0.7.1':current==='M7'?'m7-v0.7.0':'m6-v0.6.0';
 const guide=stage?stage.guide:current==='M10'?'install-m10':current==='M92'?'install-m92':current==='M91'?'install-m91':current==='M9'?'install-m9':current==='M8'?'install-m8':current==='M75'?'install-m75':current==='M74'?'install-m74':current==='M73'?'install-m73':current==='M72'?'install-m72':current==='M71'?'install-m71':current==='M7'?'install-m7':'install-m6';
 const stem=stage||current==='M10'?'EngacerOS':'EngineOS',product=stage||current==='M10'?'Engacer OS':'Engine OS';
 const isoTag=current==='M91'?'m9-v0.9.0':tag,isoName=stage?stage.image.replace('EngacerOS-',''):current==='M91'?'M9':current;
 if(!daily){
 add('text',{text:`Download original Engacer OS and historical Engine OS release files directly from GitHub. Check the complete SHA256 value before booting. ${currentLabel} provides the current graphical installer${current!=='M6'?' and installed desktop':''}; use a separate test VM, a supported disposable test target and disable Secure Boot for public unsigned media. Earlier releases remain historical.`,size:17,color:'#152434'});
 if(releases.some(r=>r.tag_name===tag))add('richtext',{html:`<p><strong>Start here: <a href="${GH}/releases/download/${isoTag}/${stem}-${isoName}.iso">Download the standard ${product} ${currentLabel} ISO</a></strong></p><p>Use the standard ISO for ordinary VMware testing; NIGHT/MINIMAL/U1 images are separate distribution or update examples. Download the accompanying third-party notices. <a href="${SITE}/blog/docs-handbook-${guide}">Follow the installation tutorial</a>.</p>`,size:17});
   if((stage||['M72','M73','M74','M75','M8','M9','M91','M92','M10'].includes(current)))add('richtext',{html:`<p><strong><a href="${GH}/releases/download/${tag}/${stage?stage.image:stem+'-'+current}-VMware.zip">Easiest start: download the prepared VMware ZIP</a></strong>. Extract it all, open ${stem}.vmx, follow Next and Install, then choose ${(stage||['M75','M8','M9','M91','M92','M10'].includes(current))?'Restart to '+product:'Open desktop'}. A new blank growable SATA disk is included; networking is unnecessary.</p>`,size:17});
 if(['M8','M9','M91','M92','M10'].includes(current))add('richtext',{html:`<p>M8 adds one original Windows console profile: install the included 7-Zip 26.06 x64 MSI, run its original executable, create/extract a fresh test archive and remove the app. Open Start → Windows Apps. General Windows GUI/MSI, existing-archive updates and DOS remain unqualified. <a href="${SITE}/blog/docs-handbook-windows-apps-m8">App tutorial and exact limits</a>.</p>`,size:17});
if(['M9','M91','M92','M10'].includes(current))add('richtext',{html:`<p>M9 adds automatic supported VMware graphics and pointer binding, RAM composition and cached Files-window movement. This is bounded 2D presentation; 3D acceleration, runtime display changes and universal hardware support remain future work. <a href="${SITE}/blog/docs-milestones-m9">Scope and remaining hardware work</a>.</p>`,size:17});
 add('richtext',{html:`<p><a href="${GH}/releases">Official release history</a> · <a href="${SITE}/blog/docs-releases-${tag.replaceAll('.','-')}">VMware setup and verification</a> · <a href="${SITE}/blog/docs-handbook-${guide}">Missing disk?</a></p>`,size:17});
 if(current==='M10')add('richtext',{html:`<p>M10 adds Settings > Devices, saved US QWERTY/Dvorak choices, qualified mouse scrolling and guarded FAT32 USB file copies with safe removal and reconnect. Broader network/audio/GPU hardware phases remain in progress. <a href="${SITE}/blog/docs-handbook-hardware-m10">Devices and USB tutorial</a>.</p>`,size:17});
 if(current==='M92')add('richtext',{html:`<p>M9.2 adds automatic writable IDE, supported SCSI, NVMe and VirtIO Block controller paths alongside SATA/AHCI. Qualification is per named controller and firmware, with actual installation, persisted files and independent startup. Desktop windows can overlap screen edges while keeping a reachable caption. <a href="${SITE}/blog/docs-milestones-m9-2">Controller matrix and remaining hardware work</a>.</p>`,size:17});
 if(current==='M91')add('richtext',{html:`<p>M9.1 fixes the VMware starter PCIe configuration with Ethernet and sound enabled. The included M9 ISO is unchanged. The older M9 ZIP has a known startup defect. IDE installation and unqualified SCSI controllers remain unsupported.</p>`,size:17});
 }
 let stable=false;const labels=new Map();for(const r of releases){labels.set(r.tag_name,releaseLabel(r,stable,stage?.tag));if(!r.prerelease)stable=true;}
 const groups=releaseGroups(releases,tag);
 const renderRelease=(add,r)=>{
   const label=groups.current.includes(r)?(daily?'Current x64 release':labels.get(r.tag_name)):r.prerelease?'Design only — no ISO':'Earlier release';
   const displayName=(r.name||r.tag_name).replace(/\b(?:Codename:\s*)?Engine OS\b/gi,'Engacer OS');
   add('heading',{text:`${displayName} — ${label}`,level:2,size:27,color:'#152434'});
   add('richtext',{html:`<p>Published ${escape(r.published_at?.slice(0,10)||'unknown')} · <a href="${escape(r.html_url)}">Official release notes</a></p>`,size:15});
   const assets=[...r.assets].sort((a,b)=>{const rank=n=>/^EngineOS-(?:M6(?:U1|MINIMAL)|M7NIGHT|M71NIGHT|M74MINIMAL)\.iso$/i.test(n)?4:/\.iso$/i.test(n)?0:/\.img$/i.test(n)?1:/sha256/i.test(n)?2:3;return rank(a.name)-rank(b.name)});
   for(const a of assets)add('richtext',{html:`<p><a href="${escape(a.browser_download_url)}"><strong>Download ${escape(a.name)}</strong></a> — ${(a.size/1048576).toFixed(2)} MiB</p>${a.digest?`<pre><code>${escape(a.digest)}</code></pre>`:''}`,size:16});
 };
 for(const r of groups.current)renderRelease(add,r);
 if(groups.archives.length)add('richtext',{html:'<h2>Earlier releases</h2><p>Historical downloads keep their original files, notices and checksums. Use the current release above for ordinary testing.</p><ul>'+groups.archives.map((rows,i)=>`<li><a href="${SITE}/blog/downloads-archive-${i+1}">Historical downloads ${i+1} — ${escape(rows[0].tag_name)} to ${escape(rows.at(-1).tag_name)}</a></li>`).join('')+'</ul>',size:17});
 for(let i=0;i<groups.archives.length;i++){
   const blocks=[],append=(type,props)=>blocks.push({id:`engine-download-archive-${i+1}-${blocks.length+1}`,type,props});
   append('richtext',{html:generationSource,size:14});
   append('richtext',{html:`<p><strong>Historical downloads — page ${i+1} of ${groups.archives.length}.</strong> Earlier releases qualify only their own bytes. <a href="${SITE}/blog/downloads">Return to current downloads</a>.</p>`,size:17});
   for(const r of groups.archives[i])renderRelease(append,r);
   append('richtext',{html:`<p><a href="${SITE}/blog/downloads">Current downloads</a>${i?` · <a href="${SITE}/blog/downloads-archive-${i}">Previous archive</a>`:''}${i+1<groups.archives.length?` · <a href="${SITE}/blog/downloads-archive-${i+2}">Next archive</a>`:''}</p>`,size:17});
   posts.push({id:`engine-download-archive-${i+1}`,slug:`downloads-archive-${i+1}`,title:`Historical downloads — ${i+1} of ${groups.archives.length}`,excerpt:`Historical Engacer OS release assets and complete checksums, page ${i+1}. Use current downloads for the qualified release.`,status:'published',bodyFormat:'brix',blocks,category:'downloads',tags:['Downloads','Historical'],author:'Engacer OS project',date:new Date().toISOString().slice(0,10),featured:false,meta:[{key:'engine_source_path',value:`@release-archive/${i+1}`},{key:'engine_source_commit',value:ref}]});
 }
 posts.push({id:'engine-downloads',slug:'downloads',title:'Downloads and SHA256 verification',excerpt:`Current ${currentLabel} downloads, exact checksums and linked historical release archives.`,status:'published',bodyFormat:'brix',blocks:downloads,category:'downloads',tags:['Downloads','Releases'],author:'Engacer OS project',date:new Date().toISOString().slice(0,10),featured:true,meta:[{key:'engine_source_path',value:'@releases'},{key:'engine_source_commit',value:ref}]});
 const index=[];const push=(type,props)=>index.push({id:`engine-docindex-${index.length+1}`,type,props});
 push('richtext',{html:generationSource,size:14});
 if(daily)push('richtext',{html:`<p><strong>Current release: Engacer OS ${escape(currentLabel)}</strong> · <a href="${SITE}/blog/downloads">Download and verify the ISO</a> · <a href="${SITE}/blog/${slugFor(dailyGuide)}">Read the release scope</a></p>`,size:17});
 push('text',{text:'Choose what you want to do. Use the current qualified download and its matching installation and release guide. Earlier guides explain retained features; their original milestone qualification remains historical.',size:17,color:'#152434'});
 push('richtext',{html:`<p><a href="${SITE}/blog/docs-handbook-index">Start with the handbook</a> · <a href="${SITE}/blog/downloads">Downloads &amp; checksums</a> · <a href="${SITE}/blog/docs-roadmap-status">Current capabilities and limitations</a></p>`,size:17});
 const organized=portalGroups(posts,{strict:true});
 for(const group of organized.groups){
   const blocks=[{id:`portal-${group.id}-source`,type:'richtext',props:{html:generationSource,size:14}},{id:`portal-${group.id}-intro`,type:'text',props:{text:group.description,size:17}},{id:`portal-${group.id}-links`,type:'richtext',props:{html:'<ol>'+group.posts.map(p=>`<li><a href="${SITE}/blog/${p.slug}">${escape(p.readerTitle)}</a></li>`).join('')+'</ol>',size:17}},{id:`portal-${group.id}-route`,type:'richtext',props:{html:'<p><a href="'+SITE+'/blog/documentation">All current task guides</a> · '+organized.groups.map(g=>`<a href="${SITE}/blog/guide-${g.id}">${escape(g.title)}</a>`).join(' · ')+'</p>',size:15}}];
   posts.push({id:`engine-portal-${group.id}`,slug:`guide-${group.id}`,title:group.title+' — Engacer OS guides',excerpt:group.description,status:'published',bodyFormat:'brix',blocks,category:'handbook',tags:['Current guides',group.title],author:'Engacer OS project',date:new Date().toISOString().slice(0,10),featured:false,meta:[{key:'engine_source_path',value:`@portal/${group.id}`},{key:'engine_source_commit',value:ref}]});
 }
 for(const group of organized.groups){
   push('heading',{text:group.title,level:2,size:27,color:'#152434'});
   push('text',{text:group.description,size:17,color:'#526674'});
   push('richtext',{html:'<ol>'+group.posts.map(p=>`<li><a href="${SITE}/blog/${p.slug}">${escape(p.readerTitle)}</a></li>`).join('')+'</ol>',size:17});
 }
 push('richtext',{html:`<h2>Project history and full reference</h2><p>Older milestones and technical records are kept separately from the current user route. <a href="${SITE}/blog/${portal.archiveSlug}">Browse the ordered archive and full reference</a>.</p>`,size:17});
 const archive=[{id:'engine-archive-source',type:'richtext',props:{html:generationSource+`<p>Historical guides, milestone decisions and technical reference. For ordinary use, <a href="${SITE}/blog/documentation">return to the current task guides</a>. Earlier stage scope remains historical.</p>`,size:16}}];
 const partitions=[['Milestone plans and progress',p=>sourcePathForArchive(p).startsWith('docs/milestones/')],['Historical installation and release records',p=>sourcePathForArchive(p).startsWith('docs/releases/')||/\/install-/.test(sourcePathForArchive(p))||p.slug.startsWith('downloads-archive-')],['Technical and earlier user reference',()=>true]];
 const left=new Map(organized.archive.map(p=>[p.slug,p]));
 for(const [title,predicate] of partitions){const rows=[...left.values()].filter(predicate);if(!rows.length)continue;rows.forEach(p=>left.delete(p.slug));archive.push({id:`engine-archive-${archive.length}`,type:'richtext',props:{html:`<h2>${escape(title)}</h2><ul>`+rows.map(p=>`<li><a href="${SITE}/blog/${p.slug}">${escape(p.title)}</a></li>`).join('')+'</ul>',size:16}});}
 posts.push({id:'engine-docarchive',slug:portal.archiveSlug,title:'Project history and full reference',excerpt:'Naturally ordered milestone history, earlier releases and complete technical reference. Current task guides are separate.',status:'published',bodyFormat:'brix',blocks:archive,category:'handbook',tags:['Archive','Reference'],author:'Engacer OS project',date:new Date().toISOString().slice(0,10),featured:false,meta:[{key:'engine_source_path',value:'@documentation-archive'},{key:'engine_source_commit',value:ref}]});
 posts.push({id:'engine-documentation',slug:'documentation',title:'Documentation — choose your task',excerpt:'Start here, install, use Engacer OS, customize, or explore project development. Current task guides first; milestone history separately archived.',status:'published',bodyFormat:'brix',blocks:index,category:'handbook',tags:['Handbook','Index'],author:'Engacer OS project',date:new Date().toISOString().slice(0,10),featured:true,meta:[{key:'engine_source_path',value:'@index'},{key:'engine_source_commit',value:ref}]});
 if(x35)for(const p of posts){
   const links='<p><strong>Engacer OS X35</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x35">Installation generations and stale handles</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X35 checks the stored installation generation before admitting a replacement and tests access after a same-path reinstall. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x35',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x34)for(const p of posts){
   const links='<p><strong>Engacer OS X34</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x34">Recovery after interrupted MSI installation</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X34 checks the saved transaction record again before publishing a Windows MSI installation. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x34',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x33)for(const p of posts){
   const links='<p><strong>Engacer OS X33</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x33">Updating and repairing an app alongside a running service</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X33 requires a successful commit for staged MSI updates and repairs and checks that another app’s service stays usable. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x33',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x32)for(const p of posts){
   const links='<p><strong>Engacer OS X32</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x32">Concurrent app isolation across x86 and x64</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X32 adds GetTempPathW for 32-bit programs and tests two running applications with matching DLL, registry and temporary file names. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x32',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x31)for(const p of posts){
   const links='<p><strong>Engacer OS X31</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x31">Reviewed x86 setup with an x64 child</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X31 runs supported 32-bit Windows setup programs in a private installation area and can launch their installed x64 programs after reboot. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x31',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x30)for(const p of posts){
   const links='<p><strong>Engacer OS X30</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x30">Private x86 and x64 registry views</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X30 keeps separate 32-bit and 64-bit machine registry values for each Windows application. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x30',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x29)for(const p of posts){
   const links='<p><strong>Engacer OS X29</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x29">Private DLLs and shared documents across architectures</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X29 loads the app’s own x86 and x64 DLLs from separate system folders while sharing user documents. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x29',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x28)for(const p of posts){
   const links='<p><strong>Engacer OS X28</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x28">Inherited pipes between x86 and x64 processes</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X28 transfers data through inherited pipes between 32-bit and 64-bit Windows processes. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x28',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x27)for(const p of posts){
   const links='<p><strong>Engacer OS X27</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x27">Mixed x86 and x64 process launches</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X27 starts x86 children from x64 parents and x64 children from x86 parents in the same installed application. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x27',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x26)for(const p of posts){
   const links='<p><strong>Engacer OS X26</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x26">Standalone x86 console applications</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X26 runs an installed, unmodified 32-bit Windows console application on two data files before and after a cold boot. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x26',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x25)for(const p of posts){
   const links='<p><strong>Engacer OS X25</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x25">private x86 DLL dependencies</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X25 loads private x86 libraries beside the executable and releases dependencies after their final use. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x25',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x24)for(const p of posts){
   const links='<p><strong>Engacer OS X24</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x24">x86 threads and local storage</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X24 runs x86 worker threads with separate local values, event signalling and timed waits. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x24',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x23)for(const p of posts){
   const links='<p><strong>Engacer OS X23</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x23">x86 exception handling</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X23 checks the x86 thread context before resuming after a handled exception. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x23',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x22)for(const p of posts){
   const links='<p><strong>Engacer OS X22</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x22">x86 file and memory calls</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X22 supports x86 helpers that allocate private memory and read and write files through Windows imports. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x22',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x21)for(const p of posts){
   const links='<p><strong>Engacer OS X21</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x21">Native x86 helper startup</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X21 starts supported x86 helpers from a Windows x64 process with a private stack and thread environment. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x21',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x20)for(const p of posts){
   const links='<p><strong>Engacer OS X20</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x20">PE32 mapping and inspection</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X20 checks supported 32-bit Windows executables in a private address space without starting them. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x20',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x19)for(const p of posts){
   const links='<p><strong>Engacer OS X19</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x19">Verified x64 installer helpers</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X19 checks a supported x64 helper’s exit code and output before committing an MSI installation. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x19',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x18)for(const p of posts){
   const links='<p><strong>Engacer OS X18</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x18">Temporary MSI storage</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X18 can temporarily store a selected MSI helper without running it. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x18',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x17)for(const p of posts){
   const links='<p><strong>Engacer OS X17</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x17">MSI action planning</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X17 reports the selected MSI action without running it. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x17',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x16)for(const p of posts){
   const links='<p><strong>Engacer OS X16</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x16">Installer diagnostics</a> · <a href="'+SITE+'/blog/docs-roadmap-x16-x45">X16–X45 roadmap</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>X16 identifies the embedded installer architecture. Firefox and Thunderbird still cannot install. Use a disposable VM.</p>':'';
   p.blocks.unshift({id:'release-x16',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x14)for(const p of posts){
   const links='<p><strong>Engacer OS X14</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x14">Desktop tests and limitations</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>Read the X14 report for the tested editor, archive formats and file transfer limits. Use a disposable VM for testing.</p>':'';
   p.blocks.unshift({id:'release-x14',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x13)for(const p of posts){
   const links='<p><strong>Engacer OS X13</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x13">Missing DLLs and cancellation tests</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>When a required DLL is missing, choose Resolve dependency in Windows Apps. Check the MSI and target app or go back to cancel. Use a disposable VM for testing.</p>':'';
   p.blocks.unshift({id:'release-x13',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x12)for(const p of posts){
   const links='<p><strong>Engacer OS X12</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x12">Private DLLs and installation tests</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>Double-click a supported MSI for a separate installation. To add a private component, select the owner in Windows Apps and choose Add dependency. Use a disposable VM for testing.</p>':'';
   p.blocks.unshift({id:'release-x12',type:'richtext',props:{html:links+summary,size:17}});
 }
 if(x11)for(const p of posts){
   const links='<p><strong>Engacer OS X11</strong> · <a href="'+SITE+'/blog/downloads">Downloads and SHA-256</a> · <a href="'+SITE+'/blog/docs-roadmap-x11">Five concurrent x64 tasks and test results</a></p>';
   const summary=['downloads','documentation','guide-start'].includes(p.slug)?'<p>Use a fresh virtual disk. X11 ran five independent x64 test programs in QEMU. Cancelling one left four correct results. Physical USB boot remains unverified.</p>':'';
   p.blocks.unshift({id:'release-x11',type:'richtext',props:{html:links+summary,size:17}});
 }
 assertPostBounds(posts);
 const result={version:1,source_commit:ref,publisher_commit:publisherRef,generated:new Date().toISOString(),site_id:'b66d0e83-7987-4856-b702-e8d93234b6cd',site_slug:'codename-engine-os-ltvck',page:{blog:{posts,categories:Object.entries(categoryNames).map(([handle,title])=>({handle,title}))}}};
 const out=output||path.join(root,'build/brix/site-content.json');fs.mkdirSync(path.dirname(out),{recursive:true});fs.writeFileSync(out,JSON.stringify(result));
 console.log(JSON.stringify({documents:paths.length,articles:posts.length,releases:releases.length,blocks:posts.reduce((n,p)=>n+p.blocks.length,0),source_commit:ref,output:path.relative(root,out).replaceAll('\\','/')}));
 return result;
}
if(process.argv[1]&&path.resolve(process.argv[1])===fileURLToPath(import.meta.url))build(process.argv[2]);
