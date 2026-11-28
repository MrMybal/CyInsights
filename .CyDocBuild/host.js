// Application-owned preferences and compatibility; the CyDoc reader is unmodified.
(()=>{
  try { if(!localStorage.getItem('cydoc:theme')) localStorage.setItem('cydoc:theme','nord'); } catch {}
  function normalize(){
    let hash=location.hash;
    if(hash.startsWith('#manual:'))hash='#/en/'+encodeURIComponent(hash.slice(8));
    const [path,query='']=hash.split('?'),params=new URLSearchParams(query);
    if(params.get('preferred')==='auto'){
      params.delete('preferred');let locale;
      try{locale=localStorage.getItem('cyinsights-help-locale');}catch{}
      const parts=path.split('/');
      if(locale==='fr'||locale==='en')parts[1]=locale;
      hash=parts.join('/')+(params.size?'?'+params:'');
    }
    if(hash!==location.hash)history.replaceState(null,'',hash);
  }
  function remember(){const locale=location.hash.split('/')[1];if(locale==='en'||locale==='fr')try{localStorage.setItem('cyinsights-help-locale',locale);}catch{}}
  // The browser can reuse this document when Help/F1 changes only the fragment.
  // Run before CyDoc's hashchange listener so it reads the normalized route.
  function route(){normalize();remember();}
  addEventListener('hashchange',route);route();
})();
