import test from 'node:test';
import assert from 'node:assert/strict';
import {createBridge,validHostMessage} from '../bridge.js';
import {initialState} from '../state.js';
import {dockPage,validDockState,updateDockSettingsSearch,clearDockSettingsSearch} from '../dock.js';

const base={version:1,type:'dock-state',enabled:true,running:true,material:'liquid-glass',reflection:false,systemTray:false,
  iconScale:100,position:50,bottomOffset:0,iconSpacing:10,pinned:0,added:0,materialStatus:'inactive',loadStatus:'loaded',
  error:'',result:'applied',saved:true};
const sends=(...parts)=>{const sent=[];return createBridge({postMessage:value=>sent.push(value)}).send(...parts)?sent[0]:null;};

test('Dock indicator, label, interaction and performance defaults are backward compatible',()=>{
  assert.equal(validDockState(base),true);
  const state=initialState().dock;
  assert.equal(state.showRunningIndicator,true);
  assert.equal(state.runningIndicatorStyle,'dot');
  assert.equal(state.showLabels,true);
  assert.equal(state.labelFontSize,12);
  assert.equal(state.labelBackgroundColor,0x1c1c1e);
  assert.equal(state.doubleClickLaunch,false);
  assert.equal(state.fullContextMenu,false);
  assert.equal(state.performanceMode,'quality');
});

test('Dock personalization state and native commands enforce their ranges',()=>{
  const message={...base,showRunningIndicator:false,runningIndicatorStyle:'glow',runningIndicatorSize:160,
    runningIndicatorOffset:12,showLabels:false,labelFontSize:18,labelTextColor:0xffffff,labelBackgroundColor:0,
    labelBackgroundOpacity:45,labelCornerRadius:16,doubleClickLaunch:true,fullContextMenu:true,performanceMode:'power-saving'};
  assert.equal(validDockState(message),true);
  assert.equal(validHostMessage(message),true);
  for(const fields of [{runningIndicatorStyle:'wave'},{runningIndicatorSize:59},{runningIndicatorOffset:13},
    {labelFontSize:19},{labelTextColor:0x1000000},{labelBackgroundOpacity:101},{labelCornerRadius:17},
    {doubleClickLaunch:1},{performanceMode:'automatic'}])
    assert.equal(validDockState({...message,...fields}),false);
  for(const parts of [
    ['dock','runningIndicatorStyle','glow'],['dock','runningIndicatorSize',160],['dock','runningIndicatorOffset',12],
    ['dock','labelFontSize',18],['dock','labelTextColor',16777215],['dock','labelBackgroundColor',0],
    ['dock','labelBackgroundOpacity',45],['dock','labelCornerRadius',16],
    ['dock','doubleClickLaunch',true],['dock','fullContextMenu',true],['dock','performanceMode','power-saving']])
    assert.notEqual(sends(...parts),null,parts.join('|'));
  for(const parts of [['dock','runningIndicatorSize',161],['dock','labelTextColor',16777216],
    ['dock','labelBackgroundColor',-1],['dock','performanceMode','automatic']])
    assert.equal(sends(...parts),null,parts.join('|'));
});

test('Dock personalization controls are rendered with confirmed values',()=>{
  const state={...initialState(),dock:{...initialState().dock,enabled:true,running:true,runningIndicatorStyle:'pill',
    runningIndicatorSize:135,labelFontSize:16,labelTextColor:0x123456,labelBackgroundColor:0xabcdef,
    labelBackgroundOpacity:55,doubleClickLaunch:true,fullContextMenu:true,performanceMode:'balanced'},dockStatus:'idle'};
  const html=dockPage(state,'settings');
  for(const id of ['dock-label-font-size','dock-label-text-color','dock-label-background-color','dock-label-background-opacity',
    'dock-label-corner-radius','dock-running-indicator-size','dock-running-indicator-offset','dock-performance-mode'])
    assert.match(html,new RegExp(`id="${id}"`));
  assert.match(html,/data-action="dock-show-labels"/);
  assert.match(html,/data-action="dock-show-running-indicator"/);
  assert.match(html,/data-action="dock-double-click-launch"[^>]*class="switch checked"|class="switch checked"[^>]*data-action="dock-double-click-launch"/);
  assert.match(html,/data-dock-indicator-style="pill" aria-pressed="true"/);
  assert.match(html,/data-dock-performance="balanced" aria-pressed="true"/);
  assert.match(html,/data-dock-color="dock-label-text-color" value="#123456"/);
});

test('Dock settings search finds controls on both Dock pages and clears cleanly',()=>{
  const results={hidden:true,innerHTML:''},clear={hidden:true};
  const root={querySelector:selector=>selector.includes('results')?results:selector.includes('clear')?clear:null};
  updateDockSettingsSearch(root,'透明');
  assert.equal(results.hidden,false);
  assert.match(results.innerHTML,/data-dock-search-target="dock-material"/);
  assert.match(results.innerHTML,/data-dock-search-target="dock-reflection-ratio"/);
  updateDockSettingsSearch(root,'完全不存在的设置');
  assert.match(results.innerHTML,/没有找到|No matching/);
  clearDockSettingsSearch(root);
  assert.equal(results.hidden,true);
  assert.equal(results.innerHTML,'');
  assert.equal(clear.hidden,true);
});
