// Publish generated native articles through the existing, site-scoped BrixCanvas API.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {build} from './build.mjs';

const root=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'../..');
const apiBase='https://brixcanvas.com/api/v1';
const slug='codename-engine-os-ltvck';
const fields=['title','status','excerpt','bodyFormat','blocks','category','tags','author','date','featured','meta'];
const canonical=value=>JSON.stringify(value,(_key,v)=>v&&typeof v==='object'&&!Array.isArray(v)?Object.fromEntries(Object.entries(v).sort(([a],[b])=>a.localeCompare(b))):v);
const select=p=>Object.fromEntries(fields.map(key=>[key,p[key]]));
const source=p=>p.meta?.find(m=>m.key==='engine_source_path')?.value;
const pending=p=>`Engacer OS generated draft: ${source(p)}`;
export function assertPostEqual(expected,actual){
 const mismatches=fields.filter(key=>canonical(actual?.[key])!==canonical(expected[key]));
 assert.equal(mismatches.join(', '),'',`Verification failed for ${expected.slug}: mismatched fields ${mismatches.join(', ')}`);
}


// GET and exact-body PATCH are repeatable. Never blindly retry article creation.
export function retryDelay(method,status,attempt,retryAfter,now=Date.now()){
 if(!['GET','PATCH'].includes(method)||attempt>=3)return null;
 if(status===429){
   let delay=30000;
   if(retryAfter){
     const seconds=Number(retryAfter);
     delay=Number.isFinite(seconds)?seconds*1000:Date.parse(retryAfter)-now;
     if(!Number.isFinite(delay)||delay<0)delay=30000;
   }
   // Respect a short server cooldown without exceeding the bounded workflow.
   // Longer waits stop with the advertised header, rather than retrying early.
   if(delay>600000)return null;
   return Math.max(2100,delay);
 }
 return [502,503,504,'timeout'].includes(status)?2000*2**attempt:null;
}

export function assertSite(settings){
 assert.equal(settings?.slug,slug,'The API key belongs to a different website; nothing was changed.');
 assert.equal(settings?.title,'Engacer OS','Unexpected website identity; nothing was changed.');
}

export function planSync(desired,current){
 const bySlug=new Map(),operations=[],managed=new Set(desired.map(source));
 for(const p of current){assert(!bySlug.has(p.slug),'Duplicate existing article slug');bySlug.set(p.slug,p);}
 const wanted=new Set();
 for(const p of desired){
   assert(/^[a-z0-9]+(?:-[a-z0-9]+)*$/.test(p.slug),'Invalid generated article slug');
   assert(source(p),'Generated article has no source marker');
   assert(!wanted.has(p.slug),'Duplicate generated article slug');wanted.add(p.slug);
   const old=bySlug.get(p.slug);
   if(!old){operations.push({kind:'create',post:p});continue;}
   const recovery=old.status==='draft'&&[pending(p),`Engine OS generated draft: ${source(p)}`].includes(old.excerpt)&&['Engine OS project','Engacer OS project'].includes(old.author)&&!old.content&&!old.blocks?.length;
   assert(source(old)===source(p)||recovery,`Unmanaged slug collision at ${p.slug}; nothing was changed.`);
   if(canonical(select(old))!==canonical(select(p)))operations.push({kind:'update',post:p});
 }
 for(const p of current){
   const marker=source(p);
   if(typeof marker==='string'&&(marker.endsWith('.md')||marker.startsWith('@release-archive/'))&&!managed.has(marker)&&p.status==='published')operations.push({kind:'archive',post:p});
 }
 return operations;
}

async function publish(){
 const payload=build();
 const desired=payload.page.blog.posts;
 assert.equal(payload.site_id,'b66d0e83-7987-4856-b702-e8d93234b6cd');
 if(process.argv.includes('--dry-run')){
   const plan=planSync(desired,[]);
   console.log(JSON.stringify({dry_run:true,articles:desired.length,planned:plan.length,source_commit:payload.source_commit}));return;
 }
 const key=process.env.BRIXCANVAS_ENGINEOS_KEY;
 assert(/^bx_live_[A-Za-z0-9_-]+$/.test(key||''),'Configure the site-scoped BrixCanvas publishing secret first.');
 let lastRequest=0;
 async function api(route,method='GET',body){
   for(let attempt=0;;attempt++){
     const pause=Math.max(0,2100-(Date.now()-lastRequest));if(pause)await new Promise(resolve=>setTimeout(resolve,pause));
     lastRequest=Date.now();
     let response;
     try{
       response=await fetch(apiBase+route,{method,redirect:'error',signal:AbortSignal.timeout(30000),headers:{Authorization:`Bearer ${key}`,...(body?{'Content-Type':'application/json'}:{})},...(body?{body:JSON.stringify(body)}:{})});
     }catch(error){
       const transient=['AbortError','TimeoutError'].includes(error.name)||
         (error instanceof TypeError&&error.message==='fetch failed');
       const delay=transient?retryDelay(method,'timeout',attempt):null;
       if(delay===null)throw error;
       console.warn(`BrixCanvas ${method} ${route.split('?')[0]} transport failure, retry ${attempt+1}/3 after ${delay} ms.`);
       await new Promise(resolve=>setTimeout(resolve,delay));continue;
     }
     if(response.ok)return response.json();
     const limitedCreate=method==='POST'&&route==='/posts'&&response.status===429;
     const delay=retryDelay(limitedCreate?'GET':method,response.status,attempt,response.headers.get('retry-after'));
     if(delay===null)throw Error(`BrixCanvas ${method} ${route.split('?')[0]} returned ${response.status}${response.status===429?` (Retry-After: ${(response.headers.get('retry-after')||'not provided').replace(/[^a-zA-Z0-9, :.-]/g,'').slice(0,80)})`:''}; publication stopped.`);
     await response.body?.cancel();
     console.warn(`BrixCanvas ${method} ${route.split('?')[0]} returned ${response.status}; bounded retry ${attempt+1}/3 after ${delay} ms.`);
     await new Promise(resolve=>setTimeout(resolve,delay));
     if(limitedCreate){
       const existing=(await inventory()).find(p=>p.slug===body.slug);
       if(existing){
         assert(existing.status==='draft'&&existing.excerpt===body.excerpt&&
           existing.author===body.author&&!existing.content&&!existing.blocks?.length,
           'Conflicting article after cooldown');
         return {data:existing};
       }
     }
   }
 }
 async function inventory(){
   const posts=[];for(let offset=0;;offset+=100){const r=await api(`/posts?limit=100&offset=${offset}`);assert(Array.isArray(r.data),'Invalid article inventory');posts.push(...r.data);if(posts.length>=r.total||r.data.length<100)break;assert(offset<20000,'Article inventory exceeds the bounded publisher');}return posts;
 }
 assertSite((await api('/settings')).data);
 const initial=await inventory();
 const operations=planSync(desired,initial); // Validate all collisions before the first write.
 const first=['docs-roadmap-x16','docs-roadmap-x16-x45','downloads','docs-handbook-install-2612','documentation','guide-start'];
 const priority=o=>first.includes(o.post.slug)?first.indexOf(o.post.slug):first.length;
 operations.sort((a,b)=>priority(a)-priority(b));
 console.log('Planned operations',operations.length);
 const result={created:0,updated:0,archived:0};
 for(const operation of operations){
   if((result.created+result.updated+result.archived)%25===0)console.log('Completed',result);
   const p=operation.post,route=`/posts/${p.slug}`;
   if(operation.kind==='create'){
     await api('/posts','POST',{title:p.title,slug:p.slug,status:'draft',excerpt:pending(p),author:'Engacer OS project',content:''});
     await api(route,'PATCH',{...select(p),content:''});result.created++;
   }else if(operation.kind==='update'){
     await api(route,'PATCH',{...select(p),content:''});result.updated++;
   }else{
     await api(route,'PATCH',{status:'draft',excerpt:'Archived: the canonical source document was removed. Existing article content is retained.'});result.archived++;
   }
 }
 const final=await inventory(),bySlug=new Map(final.map(p=>[p.slug,p]));
 for(const p of desired)assertPostEqual(p,bySlug.get(p.slug));
 for(const operation of operations.filter(o=>o.kind==='archive'))assert.equal(bySlug.get(operation.post.slug)?.status,'draft');
 const report={passed:true,checked_at:new Date().toISOString(),website:'https://engaceros.brixcanvas.com',source_commit:payload.source_commit,articles:desired.length,...result,unrelated_articles_preserved:initial.filter(p=>!source(p)).length};
 const out=path.join(root,'build/brix/sync-results.json');fs.writeFileSync(out,JSON.stringify(report,null,2)+'\n');
 console.log(JSON.stringify(report));
}
if(process.argv[1]&&path.resolve(process.argv[1])===fileURLToPath(import.meta.url))publish().catch(error=>{console.error(error.message);process.exitCode=1;});
