/*
2
 * Copyright 2010-2016 OpenXcom Developers.
3
 *
4
 * This file is part of OpenXcom.
5
 *
6
 * OpenXcom is free software: you can redistribute it and/or modify
7
 * it under the terms of the GNU General Public License as published by
8
 * the Free Software Foundation, either version 3 of the License, or
9
 * (at your option) any later version.
10
 *
11
 * OpenXcom is distributed in the hope that it will be useful,
12
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
13
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
14
 * GNU General Public License for more details.
15
 *
16
 * You should have received a copy of the GNU General Public License
17
 * along with OpenXcom.  If not, see <http://www.gnu.org/licenses/>.
18
 */
19
#include <algorithm>
20
#include <locale>
21
#include "NewManufactureListState.h"
22
#include "../Interface/Window.h"
23
#include "../Interface/TextButton.h"
24
#include "../Interface/ToggleTextButton.h"
25
#include "../Interface/Text.h"
26
#include "../Interface/TextEdit.h"
27
#include "../Interface/TextList.h"
28
#include "../Interface/ComboBox.h"
29
#include "../Engine/CrossPlatform.h"
30
#include "../Engine/Game.h"
31
#include "../Engine/LocalizedText.h"
32
#include "../Engine/Options.h"
33
#include "../Mod/Mod.h"
34
#include "../Mod/RuleInterface.h"
35
#include "../Mod/RuleItem.h"
36
#include "../Mod/RuleManufacture.h"
37
#include "../Savegame/SavedGame.h"
38
#include "../Savegame/Base.h"
39
#include "../Savegame/ItemContainer.h"
40
#include "ManufactureStartState.h"
41
#include "TechTreeViewerState.h"
42
#include "../Ufopaedia/Ufopaedia.h"
43

44
namespace OpenXcom
45
{
46

47
/**
48
 * Initializes all the elements in the productions list screen.
49
 * @param game Pointer to the core game.
50
 * @param base Pointer to the base to get info from.
51
 */
52
NewManufactureListState::NewManufactureListState(Base *base) : _base(base), _showRequirements(false), _refreshCategories(true), _doInit(true), _lstScroll(0)
53
{
54
	_screen = false;
55

56
	_window = new Window(this, 320, 156, 0, 22, POPUP_BOTH);
57
	_btnQuickSearch = new TextEdit(this, 48, 9, 10, 35);
58
	_btnOk = new TextButton(148, 16, 164, 154);
59
	_btnShowOnlyNew = new ToggleTextButton(148, 16, 8, 154);
60
	_txtTitle = new Text(320, 17, 0, 30);
61
	_txtItem = new Text(156, 9, 10, 62);
62
	_txtCategory = new Text(130, 9, 166, 62);
63
	_lstManufacture = new TextList(288, 80, 8, 70);
64
	_cbxFilter = new ComboBox(this, 146, 16, 10, 46);
65
	_cbxCategory = new ComboBox(this, 146, 16, 166, 46);
66

67
	touchComponentsCreate(_txtTitle, true, -1, +22);
68

69
	// Set palette
70
	setInterface("selectNewManufacture");
71

72
	add(_window, "window", "selectNewManufacture");
73
	add(_btnQuickSearch, "button", "selectNewManufacture");
74
	add(_btnOk, "button", "selectNewManufacture");
75
	add(_btnShowOnlyNew, "button", "selectNewManufacture");
76
	add(_txtTitle, "text", "selectNewManufacture");
77
	add(_txtItem, "text", "selectNewManufacture");
78
	add(_txtCategory, "text", "selectNewManufacture");
79
	add(_lstManufacture, "list", "selectNewManufacture");
80
	add(_cbxFilter, "catBox", "selectNewManufacture");
81
	add(_cbxCategory, "catBox", "selectNewManufacture");
82

83
	touchComponentsAdd("button2", "selectNewManufacture", _window);
84

85
	_colorNormal = _lstManufacture->getColor();
86
	_colorNew = Options::oxceHighlightNewTopics ? _lstManufacture->getSecondaryColor() : _colorNormal;
87
	_colorHidden = _game->getMod()->getInterface("selectNewManufacture")->getElement("listExtended")->color;
88
	_colorFacilityRequired = _game->getMod()->getInterface("selectNewManufacture")->getElement("listExtended")->color2;
89

90
	centerAllSurfaces();
91

92
	// Set up objects
93
	setWindowBackground(_window, "selectNewManufacture");
94

95
	touchComponentsConfigure();
96

97
	_txtTitle->setText(tr("STR_PRODUCTION_ITEMS"));
98
	_txtTitle->setBig();
99
	_txtTitle->setAlign(ALIGN_CENTER);
100

101
	_txtItem->setText(tr("STR_ITEM"));
102

103
	_txtCategory->setText(tr("STR_CATEGORY"));
104

105
	_lstManufacture->setColumns(3, 156, 120, 10);
106
	_lstManufacture->setSelectable(true);
107
	_lstManufacture->setBackground(_window);
108
	_lstManufacture->setMargin(2);
109
	_lstManufacture->onMouseClick((ActionHandler)&NewManufactureListState::lstProdClick, SDL_BUTTON_LEFT);
110
	_lstManufacture->onMouseClick((ActionHandler)&NewManufactureListState::lstProdClick, SDL_BUTTON_RIGHT);
111
	_lstManufacture->onMouseClick((ActionHandler)&NewManufactureListState::lstProdClick, SDL_BUTTON_MIDDLE);
112

113
	_btnOk->setText(tr("STR_OK"));
114
	_btnOk->onMouseClick((ActionHandler)&NewManufactureListState::btnOkClick);
115
	_btnOk->onKeyboardPress((ActionHandler)&NewManufactureListState::btnOkClick, Options::keyCancel);
116
	_btnOk->onKeyboardPress((ActionHandler)&NewManufactureListState::btnMarkAllAsSeenClick, Options::keyMarkAllAsSeen);
117

118
	_btnShowOnlyNew->setText(tr("STR_SHOW_ONLY_NEW"));
119
	_btnShowOnlyNew->onMouseClick((ActionHandler)&NewManufactureListState::btnShowOnlyNewClick);
120

121
	std::vector<std::string> filterOptions;
122
	filterOptions.push_back("STR_FILTER_DEFAULT");
123
	filterOptions.push_back("STR_FILTER_DEFAULT_SUPPLIES_OK");
124
	filterOptions.push_back("STR_FILTER_DEFAULT_NO_SUPPLIES");
125
	filterOptions.push_back("STR_FILTER_FACILITY_REQUIRED");
126
	filterOptions.push_back("STR_FILTER_HIDDEN");
127
	_cbxFilter->setOptions(filterOptions, true);
128
	if (Options::oxceManufactureFilterSuppliesOK)
129
	{
130
		_cbxFilter->setSelected(MANU_FILTER_DEFAULT_SUPPLIES_OK);
131
	}
132
	_cbxFilter->onChange((ActionHandler)&NewManufactureListState::cbxFilterChange);
133

134
	_catStrings.push_back("STR_ALL_ITEMS");
135
	_cbxCategory->setOptions(_catStrings, true);
136

137
	_btnQuickSearch->setText(""); // redraw
138
	_btnQuickSearch->onEnter((ActionHandler)&NewManufactureListState::btnQuickSearchApply);
139
	_btnQuickSearch->setVisible(Options::oxceQuickSearchButton);
140

141
	_btnOk->onKeyboardRelease((ActionHandler)&NewManufactureListState::btnQuickSearchToggle, Options::keyToggleQuickSearch);
142
}
143

144
/**
145
 * Initializes state (fills list of possible productions).
146
 */
147
void NewManufactureListState::init()
148
{
149
	State::init();
150

151
	if (_doInit)
152
	{
153
		fillProductionList(_refreshCategories);
154
	}
155
	_doInit = true;
156
	_refreshCategories = true;
157

158
	touchComponentsRefresh();
159
}
160

161
/**
162
 * Returns to the previous screen.
163
 * @param action A pointer to an Action.
164
 */
165
void NewManufactureListState::btnOkClick(Action *)
166
{
167
	_game->popState();
168
}
169

170
/**
171
 * LRM-click routing.
172
 * @param action A pointer to an Action.
173
 */
174
void NewManufactureListState::lstProdClick(Action* action)
175
{
176
	if (_game->isLeftClick(action, true))
177
	{
178
		lstProdClickLeft(action);
179
	}
180
	else if (_game->isRightClick(action, true))
181
	{
182
		lstProdClickRight(action);
183
	}
184
	else if (_game->isMiddleClick(action, true))
185
	{
186
		lstProdClickMiddle(action);
187
	}
188
}
189

190
/**
191
 * Opens the Production settings screen.
192
 * @param action A pointer to an Action.
193
 */
194
void NewManufactureListState::lstProdClickLeft(Action *)
195
{
196
	_lstScroll = _lstManufacture->getScroll();
197

198
	ManufacturingFilterType basicFilter = (ManufacturingFilterType)(_cbxFilter->getSelected());
199
	if (basicFilter == MANU_FILTER_FACILITY_REQUIRED)
200
		return;
201

202
	RuleManufacture* rule = _game->getMod()->getManufacture(_displayedStrings[_lstManufacture->getSelectedRow()]);
203

204
	// check and display error messages only further down the chain
205
	_refreshCategories = false;
206
	_game->pushState(new ManufactureStartState(_base, rule));
207
}
208

209
/**
210
* Changes the status (new -> normal -> hidden -> new).
211
* @param action A pointer to an Action.
212
*/
213
void NewManufactureListState::lstProdClickRight(Action *)
214
{
215
	ManufacturingFilterType basicFilter = (ManufacturingFilterType)(_cbxFilter->getSelected());
216
	if (basicFilter == MANU_FILTER_FACILITY_REQUIRED)
217
	{
218
		// display either category or requirements
219
		_showRequirements = !_showRequirements;
220
		RuleBaseFacilityFunctions baseFunc = _base->getProvidedBaseFunc({});
221

222
		for (size_t row = 0; row < _lstManufacture->getTexts(); ++row)
223
		{
224
			RuleManufacture *info = _game->getMod()->getManufacture(_displayedStrings[row]);
225
			if (info)
226
			{
227
				if (_showRequirements)
228
				{
229
					std::ostringstream ss;
230
					int count = 0;
231
					std::vector<std::string> missed = _game->getMod()->getBaseFunctionNames(~baseFunc & info->getRequireBaseFunc());
232
					for (const auto& name : missed)
233
					{
234
						if (count > 0)
235
						{
236
							ss << ", ";
237
						}
238
						ss << tr(name);
239
						count++;
240
					}
241
					_lstManufacture->setCellText(row, 1, ss.str().c_str());
242
				}
243
				else
244
				{
245
					_lstManufacture->setCellText(row, 1, tr(info->getCategory()));
246
				}
247
			}
248
		}
249
	}
250
	else
251
	{
252
		// change status
253
		const std::string rule = _displayedStrings[_lstManufacture->getSelectedRow()];
254
		int oldState = _game->getSavedGame()->getManufactureRuleStatus(rule);
255
		int newState = (oldState + 1) % RuleManufacture::MANU_STATUSES;
256
		if (!Options::oxceHighlightNewTopics)
257
		{
258
			// only switch between hidden and not hidden
259
			newState = (oldState == RuleManufacture::MANU_STATUS_HIDDEN) ? RuleManufacture::MANU_STATUS_NORMAL : RuleManufacture::MANU_STATUS_HIDDEN;
260
		}
261
		_game->getSavedGame()->setManufactureRuleStatus(rule, newState);
262

263
		if (newState == RuleManufacture::MANU_STATUS_HIDDEN)
264
		{
265
			_lstManufacture->setRowColor(_lstManufacture->getSelectedRow(), _colorHidden);
266
		}
267
		else if (newState == RuleManufacture::MANU_STATUS_NEW)
268
		{
269
			_lstManufacture->setRowColor(_lstManufacture->getSelectedRow(), _colorNew);
270
		}
271
		else
272
		{
273
			_lstManufacture->setRowColor(_lstManufacture->getSelectedRow(), _colorNormal);
274
		}
275
	}
276
}
277

278
/**
279
* Opens the TechTreeViewer for the corresponding topic.
280
* @param action Pointer to an action.
281
*/
282
void NewManufactureListState::lstProdClickMiddle(Action *)
283
{
284
	_doInit = false;
285

286
	std::string articleId = _displayedStrings[_lstManufacture->getSelectedRow()];
287
	const RuleManufacture* selectedTopic = _game->getMod()->getManufacture(articleId);
288

289
	if (_game->isCtrlPressed(true))
290
	{
291
		Ufopaedia::openArticle(_game, selectedTopic->getUfopediaType());
292
	}
293
	else
294
	{
295
		_game->pushState(new TechTreeViewerState(0, selectedTopic));
296
	}
297
}
298

299
/**
300
* Updates the production list to match the basic filter
301
*/
302

303
void NewManufactureListState::cbxFilterChange(Action *)
304
{
305
	fillProductionList(true);
306
}
307

308
/**
309
 * Updates the production list to match the category filter
310
 */
311

312
void NewManufactureListState::cbxCategoryChange(Action *)
313
{
314
	fillProductionList(false);
315
}
316

317
/**
318
* Quick search toggle.
319
* @param action Pointer to an action.
320
*/
321
void NewManufactureListState::btnQuickSearchToggle(Action *action)
322
{
323
	if (_btnQuickSearch->getVisible())
324
	{
325
		_btnQuickSearch->setText("");
326
		_btnQuickSearch->setVisible(false);
327
		btnQuickSearchApply(action);
328
	}
329
	else
330
	{
331
		_btnQuickSearch->setVisible(true);
332
		_btnQuickSearch->setFocus(true);
333
	}
334
}
335

336
/**
337
* Quick search.
338
* @param action Pointer to an action.
339
*/
340
void NewManufactureListState::btnQuickSearchApply(Action *)
341
{
342
	fillProductionList(false);
343
}
344

345
/**
346
* Filter to display only new items.
347
* @param action Pointer to an action.
348
*/
349
void NewManufactureListState::btnShowOnlyNewClick(Action *)
350
{
351
	fillProductionList(false);
352
}
353

354
/**
355
* Marks all items as seen
356
* @param action Pointer to an action.
357
*/
358
void NewManufactureListState::btnMarkAllAsSeenClick(Action *)
359
{
360
	ManufacturingFilterType basicFilter = (ManufacturingFilterType)(_cbxFilter->getSelected());
361
	if (basicFilter == MANU_FILTER_FACILITY_REQUIRED)
362
		return;
363

364
	for (const auto& name : _displayedStrings)
365
	{
366
		// mark all (new) manufacture items as normal
367
		if (_game->getSavedGame()->getManufactureRuleStatus(name) != RuleManufacture::MANU_STATUS_HIDDEN)
368
		{
369
			_game->getSavedGame()->setManufactureRuleStatus(name, RuleManufacture::MANU_STATUS_NORMAL);
370
		}
371
	}
372

373
	fillProductionList(false);
374
}
375

376
/**
377
 * Fills the list of possible productions.
378
 */
379
void NewManufactureListState::fillProductionList(bool refreshCategories)
380
{
381
	std::string searchString = _btnQuickSearch->getText();
382
	Unicode::upperCase(searchString);
383

384
	if (refreshCategories)
385
	{
386
		_cbxCategory->onChange(0);
387
		_cbxCategory->setSelected(0);
388
	}
389

390
	_showRequirements = false;
391

392
	_lstManufacture->clearList();
393
	_possibleProductions.clear();
394
	ManufacturingFilterType basicFilter = (ManufacturingFilterType)(_cbxFilter->getSelected());
395
	_game->getSavedGame()->getAvailableProductions(_possibleProductions, _game->getMod(), _base, basicFilter);
396
	_displayedStrings.clear();
397

398
	ItemContainer * itemContainer (_base->getStorageItems());
399
	int row = 0;
400
	bool hasUnseen = false;
401
	for (const auto* manuf : _possibleProductions)
402
	{
403
		if ((manuf->getCategory() == _catStrings[_cbxCategory->getSelected()]) || (_catStrings[_cbxCategory->getSelected()] == "STR_ALL_ITEMS"))
404
		{
405
			// filter
406
			bool isHidden = _game->getSavedGame()->getManufactureRuleStatus(manuf->getName()) == RuleManufacture::MANU_STATUS_HIDDEN;
407
			if (basicFilter == MANU_FILTER_DEFAULT && isHidden)
408
				continue;
409
			if (basicFilter == MANU_FILTER_DEFAULT_SUPPLIES_OK && isHidden)
410
				continue;
411
			if (basicFilter == MANU_FILTER_DEFAULT_NO_SUPPLIES && isHidden)
412
				continue;
413
			if (basicFilter == MANU_FILTER_HIDDEN && !isHidden)
414
				continue;
415

416
			bool isNew = _game->getSavedGame()->getManufactureRuleStatus(manuf->getName()) == RuleManufacture::MANU_STATUS_NEW;
417
			if (_btnShowOnlyNew->getPressed())
418
			{
419
				if (!isNew)
420
				{
421
					continue;
422
				}
423
			}
424

425
			// quick search
426
			if (!searchString.empty())
427
			{
428
				std::string projectName = tr(manuf->getName());
429
				Unicode::upperCase(projectName);
430
				if (projectName.find(searchString) == std::string::npos)
431
				{
432
					continue;
433
				}
434
			}
435

436
			// supplies calculation
437
			int productionPossible = 10; // max
438
			if (manuf->getManufactureCost() > 0)
439
			{
440
				int64_t byFunds = _game->getSavedGame()->getFunds() / manuf->getManufactureCost();
441
				if (byFunds < 10LL)
442
				{
443
					int byFundsInt = (int)byFunds;
444
					productionPossible = std::min(productionPossible, byFundsInt);
445
				}
446
			}
447
			for (auto& iter : manuf->getRequiredItems())
448
			{
449
				productionPossible = std::min(productionPossible, itemContainer->getItem(iter.first) / iter.second);
450
			}
451
			std::ostringstream ss;
452
			if (productionPossible <= 0)
453
			{
454
				if (basicFilter == MANU_FILTER_DEFAULT_SUPPLIES_OK)
455
					continue;
456
				ss << '-';
457
			}
458
			else
459
			{
460
				if (basicFilter == MANU_FILTER_DEFAULT_NO_SUPPLIES)
461
					continue;
462
				if (productionPossible < 10)
463
				{
464
					ss << productionPossible;
465
				}
466
				else
467
				{
468
					ss << '+';
469
				}
470
			}
471

472
			_lstManufacture->addRow(3, tr(manuf->getName()).c_str(), tr(manuf->getCategory()).c_str(), ss.str().c_str());
473
			_displayedStrings.push_back(manuf->getName().c_str());
474

475
			// colors
476
			if (basicFilter == MANU_FILTER_FACILITY_REQUIRED)
477
			{
478
				_lstManufacture->setRowColor(row, _colorFacilityRequired);
479
			}
480
			else
481
			{
482
				if (isHidden)
483
				{
484
					_lstManufacture->setRowColor(row, _colorHidden);
485
				}
486
				else if (isNew)
487
				{
488
					_lstManufacture->setRowColor(row, _colorNew);
489
					hasUnseen = true;
490
				}
491
			}
492
			row++;
493
		}
494
	}
495

496
	std::string label = tr("STR_SHOW_ONLY_NEW");
497
	_btnShowOnlyNew->setText((hasUnseen ? "* " : "") + label);
498
	if (_lstScroll > 0)
499
	{
500
		_lstManufacture->scrollTo(_lstScroll);
501
		_lstScroll = 0;
502
	}
503

504
	if (refreshCategories)
505
	{
506
		_catStrings.clear();
507
		_catStrings.push_back("STR_ALL_ITEMS");
508

509
		for (size_t r = 0; r < _lstManufacture->getTexts(); ++r)
510
		{
511
			RuleManufacture *info = _game->getMod()->getManufacture(_displayedStrings[r]);
512
			if (info)
513
			{
514
				bool addCategory = true;
515
				for (size_t x = 0; x < _catStrings.size(); ++x)
516
				{
517
					if (info->getCategory().c_str() == _catStrings[x])
518
					{
519
						addCategory = false;
520
						break;
521
					}
522
				}
523
				if (addCategory)
524
				{
525
					_catStrings.push_back(info->getCategory().c_str());
526
				}
527
			}
528
		}
529

530


		_cbxCategory->setOptions(_catStrings, true);
531
		_cbxCategory->onChange((ActionHandler)&NewManufactureListState::cbxCategoryChange);
532
	}
533
}
534

535
}
