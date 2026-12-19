/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 Damian Nikodem
 */
'use strict';

module.exports = {
  far: 54,
  padTexts: {
    37: [
      [/\bF4\b/g, 'A'],
      [/\bF6\b/g, 'B'],
      [/\bF8\b/g, 'C'],
      [/type "change bet\."/g, 'press Start and pick "Change the bet."']
    ],
    38: [
      [/\bF4\b/g, 'A'],
      [/\bF6\b/g, 'B'],
      [/\bF8\b/g, 'C'],
      [/type "change bet\."/g, 'press Start and pick "Change the bet."']
    ]
  },
  rooms: {
    6: {
      icons: false,
      spots: [],
      asks: [
        {
          when: 'num209',
          text: true,
          title: 'How old are you?',
          list: [
            ['18', '18'],
            ['25', '25'],
            ['40', '40'],
            ['55', '55'],
            ['70', '70'],
            ['17', '17'],
            ['100', '100'],
            ['Something else...', '~']
          ]
        },
        {
          key: true,
          title: 'Please answer a, b, c, or d:',
          list: [['a', 'a'], ['b', 'b'], ['c', 'c'], ['d', 'd'], ['Something else...', '~']]
        }
      ]
    },
    10: {
      spots: [
        {at: [75, 64, 9, 19], name: 'the meter', is: 'meter'},
        {
          at: [56, 60, 27, 25],
          name: 'the driver',
          is: 'driver',
          who: true,
          hand: [['Pay him', 'pay driver'], ['Tip him', 'tip driver']],
          talk: [
            ['Where to go?', 'ask driver'],
            ['Lefty\'s bar', 'bar', 'v65<5'],
            ['The casino', 'casino', 'v65<5'],
            ['The disco', 'disco', 'v65<5'],
            ['The store', 'store', 'v65<5'],
            ['The chapel', 'chapel', 'v65<5'],
            ['Home', 'home', 'v65<5']
          ]
        },
        {
          at: [86, 66, 18, 20],
          name: 'yourself',
          is: 'larry',
          who: true,
          look: 'look suit',
          hand: [['Get out', 'get out'], ['Look in your pockets', 'look pockets']],
          talk: 'talk larry',
          zip: 'pee'
        },
        {at: [50, 56, 60, 20], name: 'the windows', is: 'window', look: 'look out window'},
        {
          at: [33, 32, 94, 118],
          name: 'the taxi',
          is: 'taxi',
          look: 'look in taxi',
          hand: 'get out'
        }
      ],
      asks: [
        {
          when: 'v65<3',
          title: '"Where to, buddy?"',
          list: [
            ['Lefty\'s bar', 'bar'],
            ['The casino', 'casino'],
            ['The disco', 'disco'],
            ['The store', 'store'],
            ['The chapel', 'chapel'],
            ['Home', 'home']
          ]
        },
        {
          when: 'v65=5',
          title: 'The driver wants his money.',
          list: [['Pay him', 'pay driver'], ['Get out without paying', 'get out']]
        },
        {
          when: 'v65=6',
          title: 'You are there.',
          list: [['Get out', 'get out'], ['Give him a tip', 'tip driver']]
        }
      ]
    },
    11: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [['Look in your pockets', 'look pockets']],
        talk: 'talk larry',
        zip: 'pee'
      },
      {
        obj: 14,
        name: 'the dog',
        is: 'dog',
        who: true,
        hand: [
          ['Pet it', 'pet dog'],
          ['Kick it', 'kick dog'],
          ['Pick it up', 'get dog'],
          ['Smell it', 'smell dog']
        ]
      },
      {
        obj: 13,
        name: 'the taxi',
        is: 'taxi',
        stand: [80, 158],
        look: 'look in taxi',
        hand: [['Get in', 'enter taxi'], ['Smell it', 'smell taxi']],
        talk: 'call taxi'
      },
      {obj: 15, name: 'the car', is: 'cab', hand: 'get cab'},
      {at: [30, 97, 8, 15], name: 'the small sign', is: 'sign', hand: 'climb pole'},
      {at: [30, 0, 5, 154], name: 'the pole', is: 'pole', hand: 'climb pole'},
      {at: [57, 132, 22, 5], name: 'the door mat', is: 'mat', hand: 'lift mat'},
      {
        at: [57, 92, 22, 41],
        stand: [63, 135],
        name: 'the door',
        is: 'door',
        hand: [['Open it', 'open door'], ['Knock', 'knock on door']]
      },
      {at: [16, 92, 27, 28], name: 'the window', is: 'window', hand: 'break window'},
      {at: [94, 92, 29, 28], name: 'the window', is: 'window', hand: 'break window'},
      {
        at: [16, 16, 16, 30],
        name: 'the window',
        is: 'window',
        look: 'look in window',
        hand: 'break window'
      },
      {
        at: [58, 16, 18, 30],
        name: 'the window',
        is: 'window',
        look: 'look in window',
        hand: 'break window'
      },
      {
        at: [107, 16, 17, 30],
        name: 'the window',
        is: 'window',
        look: 'look in window',
        hand: 'break window'
      },
      {at: [35, 48, 71, 36], name: 'the neon sign', is: 'sign', look: 'look bar'},
      {at: [131, 0, 14, 71], name: 'the hotel sign', is: 'sign', look: 'look up'},
      {
        at: [148, 109, 12, 22],
        stand: [142, 132],
        name: 'the trash cans',
        is: 'alley',
        look: 'look alley',
        hand: [['Go there', 'look alley', undefined, 251]]
      },
      {
        at: [131, 85, 29, 40],
        stand: [142, 132],
        name: 'the alley',
        is: 'alley',
        hand: [['Go there', 'look alley', undefined, 251]]
      },
      {at: [130, 0, 30, 85], name: 'the sky', is: 'sky'},
      {at: [0, 0, 9, 60], name: 'the sky', is: 'sky'},
      {at: [9, 0, 122, 142], name: 'Lefty\'s bar', is: 'bar'},
      {at: [0, 142, 160, 15], name: 'the sidewalk', is: 'sidewalk'},
      {
        at: [0, 150, 160, 18],
        name: 'the street',
        is: 'street',
        hand: 'call taxi',
        talk: 'call taxi'
      }
    ],
    12: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [
          ['Climb out', 'climb out of trash', 'v30=14'],
          ['Climb back', 'climb back', 'v30=13'],
          ['Untie the rope', 'untie rope', 'f208'],
          ['Jump off', 'jump off', 'f200'],
          ['Look in your pockets', 'look pockets']
        ],
        talk: 'talk larry',
        zip: 'pee',
        with: {20: [['Tie it to yourself', 'tie rope to me'], ['Look at it', 'look rope']]}
      },
      {
        at: [40, 98, 31, 50],
        when: 'v30=14',
        name: 'the trash',
        is: 'trash',
        look: 'look in trash',
        hand: [
          ['Take the hammer', 'get hammer', 'here18'],
          ['Search it', 'search trash'],
          ['Climb out', 'climb out of trash']
        ]
      },
      {
        at: [40, 98, 31, 50],
        stand: [49, 150],
        near: 'f205',
        name: 'the trash bin',
        is: 'trash',
        look: [['Look in it', 'look in trash', undefined, 205]],
        hand: [
          ['Climb in', 'climb in trash'],
          ['Move it', 'push trash', undefined, 0],
          ['Close the lid', 'close lid', undefined, 0]
        ]
      },
      {
        at: [50, 19, 4, 84],
        stand: [54, 63],
        name: 'the ladder',
        is: 'ladder',
        hand: [
          ['Climb it', 'climb ladder', '!f200'],
          ['Climb down', 'climb down', 'f200', 255],
          ['Take it', 'get ladder']
        ]
      },
      {
        at: [117, 46, 4, 6],
        when: 'here19',
        stand: [84, 63],
        near: 'f202',
        name: 'something in the window',
        is: 'pills',
        look: 'look in east window',
        hand: [['Reach for it', 'lean over rail', '!f65'], ['Take it', 'get pills', 'f65']],
        with: {18: 'break window with hammer'}
      },
      {
        at: [112, 17, 18, 35],
        stand: [84, 63],
        near: 'f202',
        name: 'the east window',
        is: 'window',
        look: 'look in east window',
        hand: [
          ['Reach for it', 'lean over rail', 'f200'],
          ['Open it', 'open window', undefined, 0],
          ['Break it', 'break window', undefined, 0]
        ],
        with: {18: 'break window with hammer'}
      },
      {
        at: [66, 17, 16, 26],
        stand: [68, 62],
        near: 'f201',
        name: 'the west window',
        is: 'window',
        look: 'look in west window',
        hand: [
          ['Climb in', 'enter window', 'f200'],
          ['Close it', 'close window', 'f200'],
          ['Break it', 'break window', undefined, 0]
        ]
      },
      {
        at: [72, 42, 24, 35],
        stand: [84, 63],
        name: 'the railing',
        is: 'rail',
        hand: [
          ['Lean over it', 'lean over rail', 'f200', 202],
          ['Climb up to it', 'climb ladder', '!f200']
        ],
        with: {20: [['Tie it to the railing', 'tie rope to rail', undefined, 202]]}
      },
      {
        at: [43, 42, 29, 35],
        stand: [54, 63],
        name: 'the fire escape',
        is: 'rail',
        hand: [['Climb it', 'climb ladder', '!f200'], ['Climb down', 'climb down', 'f200', 255]],
        with: {20: 'tie rope to rail'}
      },
      {at: [14, 0, 9, 79], name: 'the hotel sign', is: 'sign'},
      {at: [140, 100, 20, 50], name: 'the fence', is: 'fence', hand: 'climb fence'},
      {
        at: [0, 150, 160, 18],
        name: 'the street',
        is: 'street',
        look: 'look down',
        hand: 'call taxi'
      },
      {at: [0, 0, 14, 120], name: 'the sky', is: 'sky'},
      {at: [9, 0, 151, 150], name: 'the alley', is: 'alley', look: 'look alley'}
    ],
    13: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [
          ['Get up', 'leave', 'v30=9'],
          ['Use the paper', 'use paper', 'v30=9'],
          ['Sit down', 'sit on toilet', 'v30=0'],
          ['Look in your pockets', 'look pockets']
        ],
        talk: 'talk larry',
        zip: 'pee',
        stand: [74, 129]
      },
      {
        at: [51, 85, 8, 54],
        stand: [55, 136],
        near: 'f208',
        name: 'the door',
        is: 'door',
        hand: [['Open it', 'open door'], ['Knock', 'knock on door']],
        zip: 'smell'
      },
      {
        at: [72, 104, 13, 22],
        stand: [74, 129],
        name: 'the toilet',
        is: 'toilet',
        look: 'look in toilet',
        hand: [
          ['Sit down', 'sit on toilet', 'v30!9'],
          ['Flush it', 'flush toilet'],
          ['Take the paper', 'get toilet paper'],
          ['Look in the tank', 'look in toilet tank']
        ],
        zip: 'pee in toilet'
      },
      {
        at: [99, 114, 5, 5],
        when: 'here6',
        stand: [92, 139],
        name: 'something shiny',
        is: 'ring',
        look: 'look in sink',
        hand: 'get ring',
        zip: 'smell'
      },
      {
        at: [100, 112, 11, 14],
        stand: [92, 139],
        name: 'the sink',
        is: 'sink',
        look: 'look in sink',
        hand: [
          ['Wash your hands', 'wash hands'],
          ['Wash your face', 'wash face'],
          ['Turn on the water', 'turn on water'],
          ['Clean it', 'clean sink']
        ],
        zip: 'smell'
      },
      {
        at: [105, 87, 7, 22],
        stand: [92, 139],
        name: 'the mirror',
        is: 'mirror',
        hand: [['Open it', 'open mirror'], ['Look behind it', 'look behind mirror']],
        zip: 'smell'
      },
      {at: [49, 60, 12, 20], name: 'the graffiti', is: 'graffiti', zip: 'smell'},
      {at: [99, 78, 9, 18], name: 'the graffiti', is: 'graffiti', zip: 'smell'},
      {at: [75, 87, 11, 10], name: 'the graffiti', is: 'graffiti', zip: 'smell'},
      {at: [73, 40, 11, 23], name: 'the lamp', is: 'lamp', zip: 'smell'},
      {at: [46, 32, 66, 118], name: 'the restroom', is: 'room', zip: 'smell'}
    ],
    14: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [['Look in your pockets', 'look pockets']],
        talk: 'talk larry',
        zip: 'pee'
      },
      {
        obj: 1,
        stand: [97, 135],
        name: 'the drunk',
        is: 'man',
        who: true,
        hand: [
          ['Wake him', 'wake man'],
          ['Search him', 'search man'],
          ['Give him a dollar', 'give man money']
        ]
      },
      {at: [47, 108, 8, 9], when: 'here9', stand: [52, 130], name: 'the rose', is: 'rose'},
      {
        at: [44, 109, 15, 20],
        stand: [52, 130],
        name: 'the table',
        is: 'table',
        hand: [['Take the rose', 'get rose', 'here9'], ['Look under it', 'look table']]
      },
      {
        at: [102, 66, 12, 54],
        stand: [100, 118],
        name: 'the door',
        is: 'door',
        hand: [['Open it', 'open door'], ['Knock', 'knock on door']]
      },
      {
        at: [61, 33, 37, 65],
        stand: [98, 120],
        name: 'the bricks',
        is: 'bricks',
        hand: 'feel bricks'
      },
      {
        at: [64, 148, 30, 20],
        stand: [76, 163],
        name: 'the way out',
        is: 'door',
        look: 'look room',
        hand: [['Go out', 'look', undefined, 253]],
        talk: 'look room',
        zip: 'look room'
      },
      {at: [60, 98, 60, 52], name: 'the floor', is: 'floor'},
      {at: [36, 20, 88, 130], name: 'the hallway', is: 'hall', look: 'look room'}
    ],
    15: {
      spots: [
        {
          obj: 0,
          name: 'yourself',
          is: 'larry',
          who: true,
          look: 'look suit',
          hand: [['Stand up', 'stand', 'v30=7'], ['Look in your pockets', 'look pockets']],
          talk: 'talk larry',
          zip: 'pee'
        },
        {
          obj: 2,
          stand: [138, 145],
          name: 'the man behind the door',
          look: 'look man',
          hand: [['Hit him', 'hit man']],
          talk: '~',
          zip: 'pee on man',
          is: 'man',
          who: true
        },
        {
          obj: 7,
          name: 'Lefty',
          is: 'lefty',
          who: true,
          hand: [['Tip him', 'tip lefty'], ['Bribe him', 'bribe lefty']],
          talk: [
            ['Talk to him', 'talk lefty'],
            ['A whiskey', 'buy whiskey'],
            ['A beer', 'buy beer'],
            ['A wine', 'buy wine'],
            ['A round for everybody', 'buy round']
          ],
          zip: 'pee on lefty'
        },
        {
          obj: 5,
          stand: [66, 134],
          name: 'the woman',
          is: 'woman',
          who: true,
          look: 'look girl',
          hand: [
            ['Touch her leg', 'touch leg'],
            ['Kiss her', 'kiss girl'],
            ['Hit her', 'hit girl']
          ],
          talk: [
            ['Say hello', 'talk girl'],
            ['Ask her out', 'ask girl date'],
            ['Offer her a drink', 'buy girl drink']
          ],
          zip: 'seduce girl'
        },
        {
          obj: 6,
          stand: [78, 134],
          name: 'the talkative man',
          look: 'look man',
          hand: [['Hit him', 'hit man']],
          talk: [['Talk to him', 'talk man'], ['Listen to him', 'listen man']],
          zip: 'pee on man',
          is: 'man',
          who: true
        },
        {
          at: [101, 94, 20, 35],
          stand: [106, 134],
          name: 'the men at the bar',
          look: 'look people',
          hand: [['Hit him', 'hit man']],
          talk: [['Talk to him', 'talk man'], ['Listen to him', 'listen man']],
          zip: 'pee on man',
          is: 'man',
          who: true
        },
        {
          at: [90, 109, 10, 20],
          stand: [90, 134],
          name: 'the empty stool',
          is: 'stool',
          hand: [['Sit down', 'sit', 'v30!7'], ['Stand up', 'stand', 'v30=7']]
        },
        {
          at: [144, 99, 7, 11],
          stand: [138, 145],
          name: 'the peephole',
          is: 'peephole',
          look: 'look in peephole',
          hand: 'knock on door'
        },
        {
          at: [139, 86, 16, 66],
          stand: [138, 145],
          name: 'the padded door',
          is: 'door',
          hand: [['Knock', 'knock on door'], ['Open it', 'open door'], ['Break it', 'break door']],
          talk: '~'
        },
        {at: [9, 36, 20, 49], name: 'the moose', is: 'moose'},
        {obj: 4, stand: [28, 131], name: 'the jukebox', is: 'jukebox', hand: 'play jukebox'},
        {at: [27, 81, 6, 14], name: 'the pictures', is: 'pictures'},
        {obj: 3, name: 'the fan', is: 'fan'},
        {at: [76, 32, 5, 24], name: 'the fan', is: 'fan'},
        {at: [78, 52, 40, 21], name: 'the painting', is: 'painting'},
        {at: [52, 70, 25, 20], name: 'the pictures', is: 'pictures'},
        {at: [127, 78, 11, 25], name: 'the pictures', is: 'pictures'},
        {
          at: [85, 72, 28, 19],
          name: 'the bottles',
          is: 'liquor',
          hand: [
            ['A whiskey', 'buy whiskey'],
            ['A beer', 'buy beer'],
            ['A wine', 'buy wine'],
            ['A round for everybody', 'buy round']
          ]
        },
        {
          at: [34, 65, 18, 46],
          stand: [42, 103],
          name: 'the way to the back',
          is: 'door',
          look: 'look room',
          hand: [['Go there', 'look', undefined, 251]],
          talk: 'look room',
          zip: 'look room'
        },
        {
          at: [68, 150, 24, 18],
          stand: [78, 163],
          name: 'the way out',
          is: 'door',
          look: 'look room',
          hand: [['Go out', 'look', undefined, 253]],
          talk: 'look room',
          zip: 'look room'
        },
        {
          at: [52, 90, 82, 38],
          stand: [90, 134],
          name: 'the bar',
          is: 'bar',
          hand: [['Sit down', 'sit', 'v30!7'], ['Stand up', 'stand', 'v30=7']]
        },
        {at: [5, 20, 150, 24], name: 'the ceiling', is: 'ceiling'},
        {at: [5, 124, 150, 44], name: 'the floor', is: 'floor'},
        {at: [5, 40, 150, 100], name: 'the walls', is: 'wall'}
      ],
      asks: [
        {
          when: 'v206=3',
          title: '"Yeah. Whatsda passwoid?"',
          list: [
            ['Ken sent me', 'ken sent me', 'f57'],
            ['Ask him for the password', 'ask password'],
            ['Say something else...', '~']
          ]
        }
      ]
    },
    16: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [['Look in your pockets', 'look pockets']],
        talk: 'talk larry',
        zip: 'pee'
      },
      {
        obj: 1,
        name: 'the pimp',
        look: 'look man',
        hand: [['Pay him', 'pay man'], ['Push him aside', 'push man'], ['Hit him', 'hit man']],
        talk: 'talk man',
        zip: 'pee on man',
        is: 'man',
        who: true,
        with: {1: 'pay man', 8: 'use remote on man'}
      },
      {
        at: [66, 124, 15, 27],
        stand: [70, 140],
        name: 'the television',
        is: 'tv',
        hand: [
          ['Turn it on', 'turn on tv', '!f56'],
          ['Turn it off', 'turn off tv', 'f56'],
          ['Change the channel', 'change channel', 'f56']
        ],
        with: {
          8: [
            ['Turn it on', 'use remote', '!f56', 202],
            ['Change the channel', 'change channel with remote', 'f56', 202]
          ]
        }
      },
      {
        at: [106, 76, 30, 58],
        stand: [60, 43],
        name: 'the stairs',
        is: 'stairs',
        hand: [['Go up', 'look stairs', undefined, 251]]
      },
      {
        at: [47, 31, 60, 60],
        stand: [60, 43],
        name: 'the stairs',
        is: 'stairs',
        look: 'look up stairs',
        hand: [['Go up', 'look stairs', undefined, 251]]
      },
      {
        at: [21, 89, 11, 48],
        stand: [32, 131],
        name: 'the door',
        is: 'door',
        hand: [['Open it', 'open door'], ['Knock', 'knock on door']]
      },
      {
        at: [39, 95, 12, 22],
        name: 'the box',
        is: 'box',
        hand: [['Open it', 'open box'], ['Move it', 'push box']]
      },
      {
        at: [85, 92, 21, 32],
        name: 'the boxes',
        is: 'box',
        hand: [['Open them', 'open box'], ['Move them', 'push box']]
      },
      {at: [72, 22, 11, 52], name: 'the lamp', is: 'lamp'},
      {at: [120, 20, 24, 130], name: 'the wall', is: 'wall', look: 'look wall'},
      {at: [14, 10, 130, 148], name: 'the storage room', is: 'room'}
    ],
    17: {
      via: ['f206', [40, 117]],
      spots: [
        {
          obj: 0,
          name: 'yourself',
          is: 'larry',
          who: true,
          look: 'look suit',
          hand: [
            ['Get dressed', 'get dressed', 'v30=26'],
            ['Undress', 'undress', 'v30=0', 215],
            ['Look in your pockets', 'look pockets']
          ],
          talk: 'talk larry',
          zip: [['Undress', 'undress', 'v30=0', 215], ['Pee', 'pee', 'v30!0']],
          stand: [30, 147]
        },
        {
          obj: 1,
          stand: [30, 147],
          name: 'the woman',
          is: 'girl',
          who: true,
          talk: 'talk girl',
          hand: [['Kiss her', 'kiss girl']],
          zip: [
            ['Undress', 'undress', 'v30=0', 215],
            ['Get into the bed', 'get in bed', 'v30=26', 215]
          ]
        },
        {
          at: [134, 131, 8, 7],
          when: 'here12',
          stand: [127, 146],
          name: 'the box of candy',
          is: 'candy'
        },
        {
          at: [130, 128, 14, 24],
          stand: [127, 146],
          name: 'the table',
          is: 'table',
          hand: [['Take the candy', 'get candy', 'here12'], ['Move it', 'push table']]
        },
        {
          at: [121, 65, 22, 54],
          stand: [122, 130],
          name: 'the window',
          is: 'window',
          look: 'look out window',
          hand: [
            ['Open it', 'open window', '!f64'],
            ['Climb out', 'climb out window', 'f64'],
            ['Close it', 'close window', 'f64']
          ]
        },
        {
          at: [14, 118, 12, 11],
          name: 'the pillow',
          is: 'pillow',
          look: 'look under pillow',
          hand: [['Take it', 'get pillow'], ['Lift it', 'lift pillow']]
        },
        {
          at: [14, 105, 43, 41],
          stand: [30, 147],
          name: 'the bed',
          is: 'bed',
          hand: [['Get in', 'get in bed', undefined, 215], ['Look under it', 'look under bed']]
        },
        {
          at: [101, 120, 29, 24],
          name: 'the clothes line',
          is: 'line',
          look: 'look clothes',
          hand: [['Take the line', 'get line'], ['Take the clothes', 'get clothes']]
        },
        {
          at: [96, 98, 14, 16],
          name: 'the radiator',
          is: 'radiator',
          hand: 'turn on radiator',
          with: {18: 'hit radiator with hammer'}
        },
        {at: [71, 26, 12, 53], name: 'the lamp', is: 'lamp'},
        {at: [14, 9, 131, 149], name: 'the bedroom', is: 'room'}
      ]
    },
    21: {
      spots: [
        {
          obj: 0,
          name: 'yourself',
          is: 'larry',
          who: true,
          look: 'look suit',
          hand: [['Look in your pockets', 'look pockets']],
          talk: 'talk larry',
          zip: 'pee'
        },
        {
          obj: 1,
          stand: [42, 128],
          near: 'f202',
          name: 'the clerk',
          is: 'clerk',
          who: true,
          talk: [
            ['Pay for what you took', 'pay clerk'],
            ['Ask for a rubber', 'buy rubber', '!has10'],
            ['Ask for breath spray', 'ask clerk spray'],
            ['Talk to him', 'talk clerk']
          ],
          hand: 'pay clerk',
          zip: 'pee on clerk',
          with: {1: 'pay clerk'}
        },
        {
          at: [13, 74, 20, 42],
          stand: [42, 128],
          name: 'the shelf behind him',
          is: 'shelf',
          look: 'look sign',
          hand: [
            ['Ask for a rubber', 'buy rubber', '!has10', 202],
            ['Ask for breath spray', 'ask clerk spray', undefined, 202]
          ]
        },
        {
          at: [7, 93, 41, 48],
          stand: [42, 128],
          name: 'the counter',
          is: 'counter',
          hand: [['Pay', 'pay clerk', undefined, 202]]
        },
        {
          at: [54, 70, 33, 42],
          stand: [60, 114],
          near: 'f205',
          name: 'the wine',
          is: 'shelf',
          hand: 'get wine'
        },
        {
          at: [59, 106, 30, 46],
          stand: [68, 153],
          near: 'f203',
          name: 'the magazines',
          is: 'magazines',
          look: 'look shelf',
          hand: 'get magazine'
        },
        {at: [87, 70, 45, 30], name: 'the liquor', is: 'shelf', hand: 'get liquor'},
        {at: [95, 88, 42, 64], name: 'the groceries', is: 'food', look: 'look shelf'},
        {at: [133, 84, 23, 58], name: 'the cooler', is: 'cooler', hand: 'open cooler'},
        {at: [68, 37, 47, 16], name: 'the sign', is: 'shop'},
        {
          at: [2, 146, 24, 22],
          stand: [6, 161],
          name: 'the way out',
          is: 'door',
          look: 'look store',
          hand: [['Go out', 'look', undefined, 253]],
          talk: 'look store',
          zip: 'look store'
        },
        {at: [5, 20, 152, 140], name: 'the store', is: 'shop'}
      ],
      asks: [
        {
          when: 'v65=101',
          title: '"Smooth or libbed?"',
          list: [['Smooth', 'smooth'], ['Ribbed', 'ribbed']]
        },
        {
          when: 'v65=102',
          title: '"Colored or plain?"',
          list: [['Colored', 'colored'], ['Plain', 'plain']]
        },
        {
          when: 'v65=103',
          title: '"Lubricated or rough-cut?"',
          list: [['Lubricated', 'lubricated'], ['Rough-cut', 'rough']]
        },
        {
          when: 'v65=104',
          title: '"Striped or plaid?"',
          list: [['Striped', 'striped'], ['Plaid', 'plaid']]
        },
        {
          when: 'v65=105',
          title: '"Peppermint or spearmint?"',
          list: [['Peppermint', 'peppermint'], ['Spearmint', 'spearmint']]
        }
      ]
    },
    22: {
      spots: [
        {
          obj: 0,
          name: 'yourself',
          is: 'larry',
          who: true,
          look: 'look suit',
          hand: [['Look in your pockets', 'look pockets']],
          talk: 'talk larry',
          zip: 'pee'
        },
        {
          obj: 14,
          name: 'the dog',
          is: 'dog',
          who: true,
          hand: [
            ['Pet it', 'pet dog'],
            ['Kick it', 'kick dog'],
            ['Pick it up', 'get dog'],
            ['Smell it', 'smell dog']
          ]
        },
        {
          obj: 13,
          name: 'the taxi',
          is: 'taxi',
          stand: [80, 156],
          look: 'look in taxi',
          hand: [['Get in', 'enter taxi'], ['Smell it', 'smell taxi']],
          talk: 'call taxi'
        },
        {obj: 15, name: 'the car', is: 'cab', hand: 'get cab'},
        {
          at: [150, 124, 10, 26],
          stand: [146, 145],
          name: 'the way to the disco',
          is: 'door',
          look: 'look street',
          hand: [['Go there', 'look', undefined, 252]],
          talk: 'look street',
          zip: 'look street'
        },
        {
          obj: 1,
          name: 'the old bum',
          look: 'look man',
          hand: [
            ['Give him a dollar', 'give man money'],
            ['Smell him', 'smell man'],
            ['Search him', 'search man']
          ],
          talk: 'talk man',
          zip: 'pee on man',
          is: 'man',
          who: true
        },
        {
          at: [60, 96, 7, 19],
          stand: [60, 139],
          name: 'the telephone',
          is: 'phone',
          hand: [['Dial a number', 'dial phone'], ['Answer it', 'answer phone']],
          talk: 'dial phone'
        },
        {
          at: [66, 0, 8, 145],
          stand: [60, 139],
          name: 'the pole',
          is: 'pole',
          look: [['Look at it', 'look pole', undefined, 201]],
          hand: 'climb pole'
        },
        {
          at: [32, 64, 16, 60],
          stand: [34, 121],
          name: 'the door of the store',
          is: 'door',
          look: 'look shop',
          hand: [['Go in', 'look shop', undefined, 251]]
        },
        {at: [48, 60, 62, 42], name: 'the window', is: 'window'},
        {at: [28, 32, 82, 28], name: 'the sign', is: 'shop'},
        {at: [131, 0, 29, 123], name: 'the closed shop', is: 'shop'},
        {at: [0, 0, 28, 100], name: 'the sky', is: 'sky'},
        {at: [0, 110, 160, 40], name: 'the sidewalk', is: 'sidewalk'},
        {at: [22, 0, 110, 124], name: 'the store', is: 'shop'},
        {
          at: [0, 150, 160, 18],
          name: 'the street',
          is: 'street',
          hand: 'call taxi',
          talk: 'call taxi'
        }
      ],
      asks: [
        {
          when: 'v65=101',
          text: true,
          title: '"What do you want to buy?"',
          list: [['Wine', 'wine'], ['Whiskey', 'whiskey'], ['Something else...', '~']]
        },
        {
          when: 'v65=102',
          text: true,
          title: '"Where do you want it?"',
          list: [
            ['To the honeymoon suite', 'honeymoon suite', 'f82'],
            ['To this telephone', 'here'],
            ['Somewhere else...', '~']
          ]
        },
        {
          when: 'into1',
          text: true,
          title: 'Please enter number:',
          list: [
            ['555-6969', '555-6969', 'f112'],
            ['555-8039', '555-8039', 'f104'],
            ['(209) 683-6858', '(209) 683-6858'],
            ['Something else...', '~']
          ]
        },
        {
          when: 'into6',
          text: true,
          title: '"What is the name of your favorite sex partner?"',
          list: [['Eve', 'eve'], ['Pat', 'pat'], ['Chris', 'chris'], ['Something else...', '~']]
        },
        {
          when: 'into7',
          text: true,
          title: '"What\'s the best part of your partner\'s anatomy?"',
          list: [
            ['Lips', 'lips'],
            ['Eyes', 'eyes'],
            ['Hands', 'hands'],
            ['Something else...', '~']
          ]
        },
        {
          when: 'into8',
          text: true,
          title: '"What do the two of you like to do together?"',
          list: [
            ['Dance', 'dance'],
            ['Cook', 'cook'],
            ['Play cards', 'play cards'],
            ['Something else...', '~']
          ]
        },
        {
          when: 'into9',
          text: true,
          title: '"What is the best part of your body?"',
          list: [
            ['Hair', 'hair'],
            ['Smile', 'smile'],
            ['Leisure suit', 'leisure suit'],
            ['Something else...', '~']
          ]
        },
        {
          when: 'into10',
          text: true,
          title: '"And, finally, name your partner\'s favorite object."',
          list: [
            ['Apple', 'apple'],
            ['Rose', 'rose'],
            ['Bottle of wine', 'bottle of wine'],
            ['Something else...', '~']
          ]
        }
      ]
    },
    23: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [['Look in your pockets', 'look pockets']],
        talk: 'talk larry',
        zip: 'pee'
      },
      {
        obj: 14,
        name: 'the dog',
        is: 'dog',
        who: true,
        hand: [
          ['Pet it', 'pet dog'],
          ['Kick it', 'kick dog'],
          ['Pick it up', 'get dog'],
          ['Smell it', 'smell dog']
        ]
      },
      {
        obj: 13,
        name: 'the taxi',
        is: 'taxi',
        stand: [80, 156],
        look: 'look in taxi',
        hand: [['Get in', 'enter taxi'], ['Smell it', 'smell taxi']],
        talk: 'call taxi'
      },
      {obj: 15, name: 'the car', is: 'cab', hand: 'get cab'},
      {
        at: [0, 124, 10, 26],
        stand: [8, 145],
        name: 'the way to the store',
        is: 'door',
        look: 'look street',
        hand: [['Go there', 'look', undefined, 254]],
        talk: 'look street',
        zip: 'look street'
      },
      {
        obj: 4,
        stand: [77, 124],
        name: 'the bouncer',
        look: 'look man',
        hand: [
          ['Bribe him', 'bribe man'],
          ['Push him aside', 'push man'],
          ['Hit him', 'hit man'],
          ['Buy a pass from him', 'buy card from man']
        ],
        talk: 'talk man',
        zip: 'pee on man',
        is: 'man',
        who: true,
        with: {14: 'give card to man'}
      },
      {at: [43, 125, 8, 22], name: 'the fire hydrant', is: 'hydrant'},
      {at: [113, 68, 8, 18], name: 'the small sign', is: 'sign', hand: 'climb pole'},
      {at: [119, 0, 8, 146], name: 'the pole', is: 'pole', hand: 'climb pole'},
      {
        at: [70, 70, 25, 48],
        stand: [78, 79],
        name: 'the way in',
        is: 'disco',
        hand: [['Go in', 'look disco', 'f202', 251], ['Go in', 'open door', '!f202']]
      },
      {at: [37, 34, 92, 33], name: 'the disco lights', is: 'light'},
      {at: [0, 0, 36, 124], name: 'the closed shop', is: 'shop', look: 'look shop'},
      {at: [128, 0, 32, 124], name: 'the closed shop', is: 'shop', look: 'look shop'},
      {at: [0, 122, 160, 28], name: 'the sidewalk', is: 'sidewalk'},
      {at: [36, 0, 92, 124], name: 'the disco', is: 'disco'},
      {
        at: [0, 150, 160, 18],
        name: 'the street',
        is: 'street',
        hand: 'call taxi',
        talk: 'call taxi'
      }
    ],
    24: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [
          ['Stand up', 'stand', 'v30=17'],
          ['Dance', 'dance'],
          ['Look in your pockets', 'look pockets']
        ],
        talk: 'talk larry',
        zip: 'pee'
      },
      {
        obj: 5,
        stand: [116, 122],
        name: 'the blond',
        is: 'girl',
        who: true,
        look: 'look girl',
        hand: [['Sit down with her', 'sit', 'v30=0'], ['Stand up', 'stand', 'v30=17']],
        talk: [['Talk to her', 'talk girl'], ['Ask her to dance', 'dance with girl']],
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [112, 92, 27, 28],
        stand: [116, 122],
        name: 'her table',
        is: 'table',
        hand: [['Sit down', 'sit', 'v30=0'], ['Stand up', 'stand', 'v30=17']]
      },
      {
        at: [96, 80, 28, 38],
        name: 'the men',
        look: 'look man',
        hand: 'hit man',
        talk: 'talk man',
        zip: 'pee on man',
        is: 'man',
        who: true
      },
      {
        at: [24, 103, 21, 57],
        name: 'the men',
        look: 'look man',
        hand: 'hit man',
        talk: 'talk man',
        zip: 'pee on man',
        is: 'man',
        who: true
      },
      {
        at: [48, 130, 17, 30],
        name: 'the man',
        look: 'look man',
        hand: 'hit man',
        talk: 'talk man',
        zip: 'pee on man',
        is: 'man',
        who: true
      },
      {
        at: [36, 105, 46, 19],
        stand: [58, 115],
        name: 'the dance floor',
        is: 'dance floor',
        hand: [['Go and dance', 'dance', undefined, 255]]
      },
      {
        at: [64, 148, 32, 20],
        stand: [76, 163],
        name: 'the way out',
        is: 'door',
        look: 'look disco',
        hand: [['Go out', 'look', undefined, 253]],
        talk: 'look disco',
        zip: 'look disco'
      },
      {at: [6, 8, 148, 154], name: 'the disco', is: 'disco'}
    ],
    25: [
      {
        at: [63, 34, 29, 16],
        name: 'her eyes',
        is: 'girl',
        who: true,
        look: 'look eyes',
        talk: [
          ['Talk to her', 'talk girl'],
          ['Ask her name', 'ask name'],
          ['Say that you love her', 'i love you'],
          ['Ask for a date', 'ask girl date']
        ],
        hand: 'wink at girl',
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [68, 67, 18, 14],
        name: 'her lips',
        is: 'girl',
        who: true,
        look: 'look lips',
        talk: [
          ['Talk to her', 'talk girl'],
          ['Ask her name', 'ask name'],
          ['Say that you love her', 'i love you'],
          ['Ask for a date', 'ask girl date']
        ],
        hand: 'kiss girl',
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [50, 8, 46, 85],
        name: 'Fawn',
        is: 'girl',
        who: true,
        look: 'look girl',
        talk: [
          ['Talk to her', 'talk girl'],
          ['Ask her name', 'ask name'],
          ['Say that you love her', 'i love you'],
          ['Ask for a date', 'ask girl date'],
          ['Ask her to dance', 'dance'],
          ['Ask her to marry you', 'marry me'],
          ['Offer her a drink', 'buy girl drink']
        ],
        hand: [
          ['Hold her hand', 'hold hand'],
          ['Touch her hair', 'touch hair'],
          ['Kiss her', 'kiss girl'],
          ['Stand up', 'stand']
        ],
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [42, 0, 72, 142],
        name: 'her hair',
        is: 'girl',
        who: true,
        look: 'look hair',
        talk: [
          ['Talk to her', 'talk girl'],
          ['Ask her name', 'ask name'],
          ['Say that you love her', 'i love you'],
          ['Ask for a date', 'ask girl date']
        ],
        hand: 'touch hair',
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [31, 88, 90, 80],
        name: 'her body',
        is: 'girl',
        who: true,
        look: 'look body',
        talk: [
          ['Talk to her', 'talk girl'],
          ['Ask her name', 'ask name'],
          ['Say that you love her', 'i love you'],
          ['Ask for a date', 'ask girl date']
        ],
        hand: 'touch girl',
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [0, 0, 160, 168],
        name: 'the rest of the disco',
        is: 'disco',
        look: 'look away',
        hand: [['Look away from her', 'look away'], ['Dance', 'dance']]
      }
    ],
    31: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [['Look in your pockets', 'look pockets']],
        talk: 'talk larry',
        zip: 'pee'
      },
      {
        obj: 1,
        stand: [30, 150],
        name: 'the dealer',
        is: 'girl',
        who: true,
        look: 'look girl',
        hand: 'play blackjack'
      },
      {
        at: [24, 120, 30, 30],
        stand: [30, 150],
        name: 'the blackjack table',
        is: 'table',
        look: 'look blackjack',
        hand: 'play blackjack',
        talk: 'talk girl'
      },
      {
        at: [36, 96, 25, 26],
        stand: [50, 123],
        name: 'the other blackjack table',
        is: 'table',
        look: 'look blackjack',
        hand: 'play blackjack'
      },
      {
        at: [110, 112, 41, 41],
        stand: [114, 155],
        name: 'the slot machines',
        is: 'slot machine',
        hand: 'play slot machine',
        talk: 'talk people'
      },
      {
        at: [92, 88, 38, 42],
        stand: [94, 130],
        name: 'the slot machines',
        is: 'slot machine',
        hand: 'play slot machine',
        talk: 'talk people'
      },
      {
        at: [54, 34, 50, 56],
        stand: [78, 95],
        name: 'the way to the hotel',
        is: 'door',
        look: 'look casino',
        hand: [['Go there', 'look', undefined, 251]],
        talk: 'look casino',
        zip: 'look casino'
      },
      {
        at: [68, 150, 24, 18],
        stand: [78, 163],
        name: 'the way out',
        is: 'door',
        look: 'look casino',
        hand: [['Go out', 'look', undefined, 253]],
        talk: 'look casino',
        zip: 'look casino'
      },
      {at: [3, 5, 155, 155], name: 'the casino', is: 'casino', look: 'look casino'}
    ],
    32: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [['Look in your pockets', 'look pockets']],
        talk: 'talk larry',
        zip: 'pee'
      },
      {
        obj: 14,
        name: 'the dog',
        is: 'dog',
        who: true,
        hand: [
          ['Pet it', 'pet dog'],
          ['Kick it', 'kick dog'],
          ['Pick it up', 'get dog'],
          ['Smell it', 'smell dog']
        ]
      },
      {
        obj: 13,
        name: 'the taxi',
        is: 'taxi',
        stand: [80, 156],
        look: 'look in taxi',
        hand: [['Get in', 'enter taxi'], ['Smell it', 'smell taxi']],
        talk: 'call taxi'
      },
      {obj: 15, name: 'the car', is: 'cab', hand: 'get cab'},
      {
        at: [150, 112, 10, 38],
        stand: [146, 145],
        name: 'the way to the chapel',
        is: 'door',
        look: 'look street',
        hand: [['Go there', 'look', undefined, 252]],
        talk: 'look street',
        zip: 'look street'
      },
      {
        obj: 3,
        name: 'the man in the barrel',
        look: 'look man',
        hand: [
          ['Buy an apple', 'buy apple'],
          ['Look in the barrel', 'look in barrel'],
          ['Take the barrel', 'get barrel']
        ],
        talk: [
          ['Talk to him', 'talk man'],
          ['Ask his name', 'ask name'],
          ['Ask his last name', 'last name']
        ],
        zip: 'pee on man',
        is: 'man',
        who: true
      },
      {
        at: [42, 73, 76, 37],
        stand: [74, 109],
        name: 'the doors',
        is: 'door',
        hand: [['Go in', 'open door', undefined, 251]]
      },
      {at: [50, 39, 58, 24], name: 'the casino sign', is: 'sign'},
      {at: [24, 97, 16, 45], name: 'the plant', is: 'plant', hand: 'look in plant'},
      {at: [117, 97, 17, 45], name: 'the plant', is: 'plant', hand: 'look in plant'},
      {at: [28, 0, 104, 44], name: 'the hotel', is: 'hotel'},
      {at: [0, 0, 28, 30], name: 'the sky', is: 'sky'},
      {at: [132, 0, 28, 30], name: 'the sky', is: 'sky'},
      {at: [0, 110, 160, 40], name: 'the sidewalk', is: 'sidewalk'},
      {at: [0, 28, 160, 112], name: 'the casino', is: 'casino'},
      {
        at: [0, 150, 160, 18],
        name: 'the street',
        is: 'street',
        hand: 'call taxi',
        talk: 'call taxi'
      }
    ],
    33: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [['Look in your pockets', 'look pockets']],
        talk: 'talk larry',
        zip: 'pee'
      },
      {
        obj: 14,
        name: 'the dog',
        is: 'dog',
        who: true,
        hand: [
          ['Pet it', 'pet dog'],
          ['Kick it', 'kick dog'],
          ['Pick it up', 'get dog'],
          ['Smell it', 'smell dog']
        ]
      },
      {
        obj: 13,
        name: 'the taxi',
        is: 'taxi',
        stand: [80, 156],
        look: 'look in taxi',
        hand: [['Get in', 'enter taxi'], ['Smell it', 'smell taxi']],
        talk: 'call taxi'
      },
      {obj: 15, name: 'the car', is: 'cab', hand: 'get cab'},
      {
        at: [0, 130, 10, 20],
        stand: [8, 145],
        name: 'the way to the casino',
        is: 'door',
        look: 'look street',
        hand: [['Go there', 'look', undefined, 254]],
        talk: 'look street',
        zip: 'look street'
      },
      {
        obj: 3,
        name: 'the man in the trench coat',
        look: 'look man',
        hand: 'get coat',
        talk: 'talk man',
        zip: 'pee on man',
        is: 'man',
        who: true
      },
      {at: [80, 72, 33, 46], stand: [91, 118], name: 'the door', is: 'door', hand: 'open door'},
      {at: [86, 7, 22, 36], name: 'the sign', is: 'shop'},
      {at: [62, 49, 68, 15], name: 'the sign', is: 'shop'},
      {at: [143, 85, 6, 17], name: 'the small sign', is: 'sign', hand: 'climb pole'},
      {at: [139, 0, 5, 146], name: 'the pole', is: 'pole', hand: 'climb pole'},
      {at: [51, 66, 19, 43], name: 'the window', is: 'window', look: 'look chapel'},
      {at: [120, 66, 19, 43], name: 'the window', is: 'window', look: 'look chapel'},
      {at: [19, 106, 61, 26], name: 'the fence', is: 'fence', hand: 'climb fence'},
      {at: [113, 106, 47, 26], name: 'the fence', is: 'fence', hand: 'climb fence'},
      {at: [58, 0, 102, 30], name: 'the sky', is: 'sky'},
      {at: [0, 130, 160, 20], name: 'the sidewalk', is: 'sidewalk'},
      {at: [0, 0, 160, 132], name: 'the chapel', is: 'chapel'},
      {
        at: [0, 150, 160, 18],
        name: 'the street',
        is: 'street',
        hand: 'call taxi',
        talk: 'call taxi'
      }
    ],
    34: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [
          ['Get married', 'get married', 'f202', 200],
          ['Look in your pockets', 'look pockets']
        ],
        talk: 'talk larry',
        zip: 'pee',
        stand: [70, 126]
      },
      {
        obj: 4,
        when: 'f203',
        stand: [70, 126],
        name: 'the minister',
        look: 'look man',
        hand: [['Pay him', 'pay man', undefined, 200]],
        talk: [['Talk to him', 'talk man'], ['Say your vows', 'say vows', 'f202', 200]],
        zip: 'pee on man',
        is: 'man',
        who: true,
        with: {1: [['Pay him', 'pay man', undefined, 200]]}
      },
      {
        obj: 3,
        when: 'f202',
        stand: [70, 126],
        name: 'Fawn',
        is: 'girl',
        who: true,
        look: 'look girl',
        hand: [['Kiss her', 'kiss girl'], ['Marry her', 'marry girl', undefined, 200]],
        talk: 'talk girl',
        zip: 'seduce girl'
      },
      {
        at: [61, 86, 8, 36],
        name: 'the candles',
        is: 'candles',
        hand: [['Take them', 'get candles'], ['Blow them out', 'blow out candles']]
      },
      {
        at: [92, 86, 8, 36],
        name: 'the candles',
        is: 'candles',
        hand: [['Take them', 'get candles'], ['Blow them out', 'blow out candles']]
      },
      {at: [69, 53, 22, 46], name: 'the window', is: 'window'},
      {at: [29, 85, 19, 56], name: 'the window', is: 'window'},
      {at: [113, 84, 18, 57], name: 'the window', is: 'window'},
      {at: [50, 98, 60, 22], name: 'the altar', is: 'altar'},
      {at: [34, 116, 35, 34], name: 'the pews', is: 'pews', hand: 'sit on pew'},
      {at: [91, 116, 35, 34], name: 'the pews', is: 'pews', hand: 'sit on pew'},
      {at: [27, 21, 107, 26], name: 'the ceiling', is: 'ceiling'},
      {
        at: [64, 138, 32, 30],
        stand: [76, 163],
        name: 'the way out',
        is: 'door',
        look: 'look chapel',
        hand: [['Go out', 'look', undefined, 253]],
        talk: 'look chapel',
        zip: 'look chapel'
      },
      {at: [27, 21, 108, 147], name: 'the chapel', is: 'chapel'}
    ],
    35: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [['Sing along', 'sing along'], ['Look in your pockets', 'look pockets']],
        talk: 'talk larry',
        zip: 'pee'
      },
      {
        at: [64, 9, 31, 117],
        stand: [76, 115],
        near: 'f200',
        name: 'the elevator',
        is: 'elevator',
        hand: [
          ['Floor 1', 'push one', undefined, undefined],
          ['Floor 2', 'push two', undefined, undefined],
          ['Floor 3', 'push three', undefined, undefined],
          ['Floor 4', 'push four', undefined, undefined],
          ['Floor 5', 'push five', undefined, undefined],
          ['Floor 6', 'push six', undefined, undefined],
          ['Floor 7', 'push seven', undefined, undefined],
          ['Floor 8', 'push eight', undefined, undefined]
        ]
      },
      {
        at: [105, 67, 7, 18],
        stand: [102, 104],
        name: 'the telephone',
        is: 'phone',
        hand: [
          ['Use it', 'use phone'],
          ['Take the gum off', 'get gum'],
          ['Look in the book', 'look phone book']
        ],
        talk: 'use phone'
      },
      {
        at: [77, 136, 7, 24],
        stand: [70, 159],
        near: 'f201',
        name: 'the ashtray',
        is: 'ashtray',
        look: 'look in ashtray',
        hand: [
          ['Take the card', 'get card', 'here14'],
          ['Look in it', 'look in ashtray', '!here14']
        ]
      },
      {at: [34, 121, 88, 36], name: 'the plants', is: 'plants', hand: 'look in plants'},
      {
        at: [114, 54, 34, 54],
        stand: [130, 103],
        name: 'the way to the cabaret',
        is: 'door',
        look: 'look sign',
        hand: [['Go there', 'look', undefined, 252]],
        talk: 'look sign',
        zip: 'look sign'
      },
      {
        at: [11, 158, 140, 10],
        stand: [76, 163],
        name: 'the way to the casino',
        is: 'door',
        look: 'look room',
        hand: [['Go there', 'look', undefined, 253]],
        talk: 'look room',
        zip: 'look room'
      },
      {at: [99, 55, 34, 12], name: 'the cabaret sign', is: 'sign'},
      {at: [11, 9, 140, 158], name: 'the lobby', is: 'room'}
    ],
    36: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [
          ['Stand up', 'stand', 'v30=17'],
          ['Sit down', 'sit', 'v30!17'],
          ['Clap', 'clap'],
          ['Look in your pockets', 'look pockets']
        ],
        talk: 'talk larry',
        zip: 'pee',
        stand: [104, 151]
      },
      {
        obj: 2,
        when: '!f200',
        name: 'the dancers',
        is: 'girls',
        who: true,
        look: 'look girls',
        hand: [['Clap', 'clap'], ['Wave', 'wave at girls']],
        talk: 'wave at girls',
        zip: 'seduce girls',
        with: {9: 'throw rose'}
      },
      {
        obj: 1,
        when: 'f200',
        name: 'the comedian',
        look: 'look man',
        hand: [['Clap', 'clap'], ['Boo', 'boo man']],
        talk: [['Talk back', 'talk man'], ['Boo', 'boo man']],
        zip: 'pee on man',
        is: 'man',
        who: true
      },
      {
        at: [40, 54, 80, 47],
        name: 'the stage',
        is: 'stage',
        hand: 'climb stage',
        with: {9: 'throw rose on stage'}
      },
      {
        at: [90, 134, 26, 23],
        stand: [104, 151],
        name: 'the free table',
        is: 'table',
        hand: [['Sit down', 'sit', 'v30!17'], ['Stand up', 'stand', 'v30=17']],
        talk: 'call waiter'
      },
      {at: [30, 104, 98, 26], name: 'the tables', is: 'table', hand: 'look ashtray'},
      {at: [48, 134, 22, 23], name: 'the table', is: 'table', hand: 'look ashtray'},
      {at: [50, 16, 60, 74], name: 'the curtain', is: 'stage'},
      {
        at: [13, 148, 28, 20],
        stand: [26, 163],
        name: 'the way out',
        is: 'door',
        look: 'look room',
        hand: [['Go out', 'look', undefined, 253]],
        talk: 'look room',
        zip: 'look room'
      },
      {at: [13, 16, 131, 152], name: 'the cabaret', is: 'room'}
    ],
    37: {
      spots: [],
      asks: [
        {
          menu: true,
          title: 'The slot machine',
          list: [['Leave', 'leave'], ['Look at the odds', 'odds']]
        }
      ]
    },
    38: {
      spots: [],
      asks: [
        {
          when: 'num255',
          text: true,
          title: 'Amount in dollars:',
          list: [
            ['$2', '2', 'v90>1'],
            ['$4', '4', 'v90>3'],
            ['$6', '6', 'v90>5'],
            ['$10', '10', 'v90>9'],
            ['$20', '20', 'v90>19'],
            ['Something else...', '~']
          ]
        },
        {
          menu: true,
          title: 'Blackjack',
          list: [
            ['Leave the table', 'leave'],
            ['Change the bet', 'change bet'],
            ['Double down', 'double down'],
            ['Split', 'split'],
            ['Surrender', 'surrender'],
            ['The rules of the house', 'rules']
          ]
        }
      ]
    },
    40: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [
          ['Sing along', 'sing along'],
          ['Jump', 'jump'],
          ['Look in your pockets', 'look pockets']
        ],
        talk: 'talk larry',
        zip: 'pee'
      },
      {
        at: [2, 84, 14, 50],
        when: 'v200=4',
        stand: [12, 131],
        near: 'f200',
        name: 'the door with the heart',
        is: 'door',
        hand: [
          ['Knock', 'knock on door'],
          ['Open it', 'open door'],
          ['Take the heart', 'get heart']
        ]
      },
      {
        at: [64, 0, 31, 138],
        stand: [76, 123],
        near: 'f205',
        name: 'the elevator',
        is: 'elevator',
        hand: [
          ['Floor 1', 'push one', undefined, undefined],
          ['Floor 2', 'push two', undefined, undefined],
          ['Floor 3', 'push three', undefined, undefined],
          ['Floor 4', 'push four', undefined, undefined],
          ['Floor 5', 'push five', undefined, undefined],
          ['Floor 6', 'push six', undefined, undefined],
          ['Floor 7', 'push seven', undefined, undefined],
          ['Floor 8', 'push eight', undefined, undefined]
        ]
      },
      {
        at: [6, 84, 9, 50],
        name: 'a door',
        is: 'door',
        hand: [['Knock', 'knock on door'], ['Open it', 'open door']]
      },
      {
        at: [23, 76, 8, 41],
        name: 'a door',
        is: 'door',
        hand: [['Knock', 'knock on door'], ['Open it', 'open door']]
      },
      {
        at: [45, 68, 12, 33],
        name: 'a door',
        is: 'door',
        hand: [['Knock', 'knock on door'], ['Open it', 'open door']]
      },
      {
        at: [101, 68, 12, 33],
        name: 'a door',
        is: 'door',
        hand: [['Knock', 'knock on door'], ['Open it', 'open door']]
      },
      {
        at: [130, 76, 9, 41],
        name: 'a door',
        is: 'door',
        hand: [['Knock', 'knock on door'], ['Open it', 'open door']]
      },
      {
        at: [150, 84, 10, 50],
        name: 'a door',
        is: 'door',
        hand: [['Knock', 'knock on door'], ['Open it', 'open door']]
      },
      {at: [11, 100, 141, 55], name: 'the plants', is: 'plants', hand: 'look down'},
      {at: [0, 0, 160, 168], name: 'the hotel', is: 'hotel', look: 'look hotel'}
    ],
    41: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [
          ['Yell', 'yell'],
          ['Undress', 'undress', 'v30!19', 200],
          ['Look in your pockets', 'look pockets']
        ],
        talk: 'talk larry',
        zip: 'pee',
        stand: [70, 139],
        with: {
          15: [['Cut the ropes', 'cut rope with knife', 'v30=19'], ['Look at it', 'look knife']]
        }
      },
      {
        obj: 2,
        stand: [70, 139],
        name: 'Fawn',
        is: 'girl',
        who: true,
        look: 'look girl',
        hand: [['Kiss her', 'kiss girl'], ['Undress her', 'undress', undefined, 200]],
        talk: 'talk girl',
        zip: [['Make love to her', 'make love', undefined, 200]]
      },
      {
        obj: 3,
        when: 'f80',
        stand: [96, 122],
        name: 'the wine',
        is: 'wine',
        look: 'look wine',
        hand: [['Pour it', 'pour wine']]
      },
      {
        at: [60, 90, 11, 10],
        stand: [54, 121],
        near: 'f202',
        name: 'the radio',
        is: 'radio',
        hand: [
          ['Turn it on', 'turn on radio', '!f204'],
          ['Turn it off', 'turn off radio', 'f204'],
          ['Change the station', 'change station'],
          ['Take it', 'get radio', undefined, 0]
        ]
      },
      {
        at: [63, 101, 37, 39],
        when: 'f81',
        stand: [70, 139],
        name: 'the bed',
        is: 'bed',
        hand: [['Take the rope', 'get rope', undefined, 200], ['Sit down', 'sit on bed']]
      },
      {
        at: [63, 101, 37, 39],
        stand: [70, 139],
        name: 'the bed',
        is: 'bed',
        hand: [['Sit down', 'sit on bed'], ['Go to sleep', 'go to sleep', undefined, 200]],
        zip: [['Make love', 'make love', undefined, 200]]
      },
      {
        at: [18, 58, 16, 78],
        name: 'the window',
        is: 'window',
        look: 'look out window',
        hand: [['Open it', 'open window'], ['Break it', 'break window']]
      },
      {
        at: [112, 84, 19, 50],
        stand: [118, 133],
        near: 'f203',
        name: 'the door',
        is: 'door',
        hand: 'open door'
      },
      {at: [13, 20, 134, 138], name: 'the honeymoon suite', is: 'suite'}
    ],
    42: [
      {
        at: [48, 30, 24, 16],
        when: 'f206',
        name: 'her eyes',
        is: 'girl',
        who: true,
        look: 'look eyes',
        talk: [
          ['Talk to her', 'talk girl'],
          ['Ask her name', 'ask name'],
          ['Say that you love her', 'i love you'],
          ['Ask for a date', 'ask girl date']
        ],
        hand: 'wink at girl',
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [60, 62, 14, 14],
        when: 'f206',
        name: 'her lips',
        is: 'girl',
        who: true,
        look: 'look lips',
        talk: [
          ['Talk to her', 'talk girl'],
          ['Ask her name', 'ask name'],
          ['Say that you love her', 'i love you'],
          ['Ask for a date', 'ask girl date']
        ],
        hand: 'kiss girl',
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [38, 0, 62, 90],
        when: 'f206',
        name: 'Faith',
        is: 'girl',
        who: true,
        look: 'look girl',
        talk: [
          ['Talk to her', 'talk girl'],
          ['Ask her name', 'ask name'],
          ['Say that you love her', 'i love you'],
          ['Ask for a date', 'ask girl date'],
          ['Ask about the elevator', 'open door for me']
        ],
        hand: [
          ['Hold her hand', 'hold hand'],
          ['Touch her hair', 'feel hair'],
          ['Kiss her', 'kiss girl']
        ],
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [40, 74, 92, 94],
        when: 'f206',
        name: 'her uniform',
        is: 'girl',
        who: true,
        look: 'look body',
        talk: [
          ['Talk to her', 'talk girl'],
          ['Ask her name', 'ask name'],
          ['Say that you love her', 'i love you'],
          ['Ask for a date', 'ask girl date']
        ],
        hand: 'touch girl',
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [0, 0, 160, 168],
        when: 'f206',
        name: 'the rest of the hall',
        is: 'area',
        look: 'look away',
        hand: 'look away'
      },
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [['Jump', 'jump'], ['Look in your pockets', 'look pockets']],
        talk: 'talk larry',
        zip: 'pee'
      },
      {
        obj: 2,
        when: '!f76',
        stand: [138, 147],
        name: 'Faith',
        is: 'girl',
        who: true,
        look: 'look girl',
        hand: [['Wave', 'wave at girl']],
        talk: 'talk girl',
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [111, 120, 29, 36],
        stand: [138, 147],
        name: 'the desk',
        is: 'desk',
        hand: [['Press the button', 'press button'], ['Climb over it', 'climb over desk']]
      },
      {
        at: [132, 57, 19, 70],
        when: 'f202',
        stand: [148, 115],
        name: 'the penthouse elevator',
        is: 'door',
        look: 'look door',
        hand: [['Go in', 'look door', undefined, 255]]
      },
      {
        at: [132, 57, 19, 70],
        stand: [136, 123],
        name: 'the penthouse elevator',
        is: 'door',
        look: 'look door',
        hand: 'open elevator door'
      },
      {
        at: [64, 4, 31, 139],
        stand: [76, 123],
        near: 'f204',
        name: 'the elevator',
        is: 'elevator',
        hand: [
          ['Floor 1', 'push one', undefined, undefined],
          ['Floor 2', 'push two', undefined, undefined],
          ['Floor 3', 'push three', undefined, undefined],
          ['Floor 4', 'push four', undefined, undefined],
          ['Floor 5', 'push five', undefined, undefined],
          ['Floor 6', 'push six', undefined, undefined],
          ['Floor 7', 'push seven', undefined, undefined],
          ['Floor 8', 'push eight', undefined, undefined]
        ]
      },
      {
        at: [6, 84, 9, 50],
        name: 'a door',
        is: 'door',
        hand: [['Knock', 'knock on door'], ['Open it', 'open door']]
      },
      {
        at: [23, 76, 8, 41],
        name: 'a door',
        is: 'door',
        hand: [['Knock', 'knock on door'], ['Open it', 'open door']]
      },
      {
        at: [45, 68, 12, 33],
        name: 'a door',
        is: 'door',
        hand: [['Knock', 'knock on door'], ['Open it', 'open door']]
      },
      {
        at: [101, 68, 12, 33],
        name: 'a door',
        is: 'door',
        hand: [['Knock', 'knock on door'], ['Open it', 'open door']]
      },
      {at: [11, 103, 101, 53], name: 'the plants', is: 'plants', hand: 'look in plants'},
      {at: [0, 0, 160, 168], name: 'the hotel', is: 'hotel', look: 'look hotel'}
    ],
    43: [
      {
        at: [66, 38, 28, 13],
        when: 'f204',
        name: 'her eyes',
        is: 'eve',
        who: true,
        look: 'look eyes',
        talk: [
          ['Talk to her', 'talk girl'],
          ['Ask her name', 'ask name'],
          ['Say that you love her', 'i love you'],
          ['Ask for a date', 'ask girl date']
        ],
        hand: 'wink at girl',
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [72, 68, 16, 12],
        when: 'f204',
        name: 'her lips',
        is: 'eve',
        who: true,
        look: 'look lips',
        talk: [
          ['Talk to her', 'talk girl'],
          ['Ask her name', 'ask name'],
          ['Say that you love her', 'i love you'],
          ['Ask for a date', 'ask girl date']
        ],
        hand: 'kiss girl',
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [114, 30, 16, 70],
        when: 'f204',
        name: 'the champagne',
        is: 'champagne',
        look: 'look wine',
        hand: 'get wine'
      },
      {
        at: [131, 64, 15, 36],
        when: 'f204',
        name: 'the glass',
        is: 'glass',
        look: 'look glass',
        hand: [['Drink from it', 'drink wine'], ['Take it', 'get glass']]
      },
      {
        at: [131, 128, 18, 40],
        when: 'f204',
        name: 'her bracelet',
        is: 'bracelet',
        look: 'look watch',
        hand: 'get watch'
      },
      {
        at: [52, 4, 54, 94],
        when: 'f204',
        name: 'Eve',
        is: 'eve',
        who: true,
        look: 'look girl',
        talk: [
          ['Talk to her', 'talk girl'],
          ['Ask her name', 'ask name'],
          ['Say that you love her', 'i love you'],
          ['Ask for a date', 'ask girl date']
        ],
        hand: [
          ['Hold her hand', 'hold hand'],
          ['Touch her hair', 'touch hair'],
          ['Kiss her', 'kiss girl']
        ],
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [0, 92, 160, 76],
        when: 'f204',
        name: 'her body',
        is: 'eve',
        who: true,
        look: 'look body',
        talk: [
          ['Talk to her', 'talk girl'],
          ['Ask her name', 'ask name'],
          ['Say that you love her', 'i love you'],
          ['Ask for a date', 'ask girl date']
        ],
        hand: 'touch girl',
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [0, 0, 160, 168],
        when: 'f204',
        name: 'the view',
        is: 'city',
        look: 'look away',
        hand: 'look away'
      },
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [
          ['Get out of the tub', 'leave tub', 'f200'],
          ['Look in your pockets', 'look pockets']
        ],
        talk: 'talk larry',
        zip: 'pee'
      },
      {
        obj: 2,
        name: 'the woman in the tub',
        is: 'eve',
        who: true,
        look: 'look girl',
        talk: 'talk girl',
        hand: [['Join her', 'enter tub', '!f200'], ['Kiss her', 'kiss girl', 'f200']],
        zip: 'seduce girl',
        with: {1: [['Give her money', 'give girl money']]}
      },
      {
        at: [57, 84, 37, 32],
        name: 'the hot tub',
        is: 'tub',
        hand: [
          ['Get in', 'enter tub', '!f200'],
          ['Get out', 'leave tub', 'f200'],
          ['Turn on the jets', 'turn on jets'],
          ['Turn off the jets', 'turn off jets']
        ]
      },
      {at: [0, 4, 160, 72], name: 'the city', is: 'city'},
      {
        at: [136, 96, 24, 72],
        stand: [150, 135],
        name: 'the way back',
        is: 'door',
        look: 'look garden',
        hand: [['Go back', 'look', undefined, 252]],
        talk: 'look garden',
        zip: 'look garden'
      },
      {at: [0, 72, 160, 96], name: 'the roof garden', is: 'garden', look: 'look garden'}
    ],
    44: [
      {
        obj: 0,
        name: 'yourself',
        is: 'larry',
        who: true,
        look: 'look suit',
        hand: [['Look in your pockets', 'look pockets']],
        talk: 'talk larry',
        zip: 'pee'
      },
      {
        at: [126, 61, 18, 82],
        stand: [126, 132],
        name: 'the elevator',
        is: 'elevator',
        hand: [['Press the button', 'press button'], ['Open it', 'open elevator']]
      },
      {at: [105, 40, 16, 56], name: 'the painting', is: 'painting', hand: 'look behind painting'},
      {at: [89, 57, 11, 21], name: 'the painting', is: 'painting', hand: 'look behind painting'},
      {
        at: [60, 129, 28, 19],
        name: 'the bearskin',
        is: 'bearskin',
        hand: [['Lift it', 'lift rug'], ['Lie down', 'lie down']]
      },
      {
        at: [67, 111, 38, 35],
        name: 'the sofa',
        is: 'sofa',
        hand: [['Sit down', 'sit on sofa'], ['Lie down', 'lie down']]
      },
      {
        at: [13, 28, 24, 112],
        stand: [4, 165],
        name: 'the terrace',
        is: 'terrace',
        look: 'look outside',
        hand: [['Go out', 'look outside', undefined, 254]]
      },
      {
        at: [96, 94, 16, 18],
        stand: [114, 103],
        name: 'the way to the bedroom',
        is: 'door',
        look: 'look room',
        hand: [['Go there', 'look', undefined, 255]],
        talk: 'look room',
        zip: 'look room'
      },
      {
        at: [48, 37, 38, 54],
        name: 'the window',
        is: 'window',
        look: 'look out window',
        hand: 'open door'
      },
      {at: [12, 16, 135, 136], name: 'the penthouse', is: 'penthouse'}
    ],
    45: {
      spots: [
        {
          at: [0, 0, 160, 168],
          when: 'f209',
          name: 'the doll',
          is: 'doll',
          look: 'look doll',
          hand: [['Use it', 'use doll'], ['Put it away', 'put doll away']],
          talk: 'talk doll',
          zip: 'use doll'
        },
        {
          obj: 0,
          name: 'yourself',
          is: 'larry',
          who: true,
          look: 'look suit',
          hand: [
            ['Come out of the closet', 'look room', 'f203', 0],
            ['Look in your pockets', 'look pockets']
          ],
          talk: 'talk larry',
          zip: 'pee'
        },
        {
          at: [112, 76, 20, 58],
          when: 'f202',
          stand: [124, 127],
          near: 'f203',
          name: 'the open closet',
          is: 'closet',
          look: [['Look in it', 'look in closet', undefined, 203]],
          hand: [
            ['Take the doll', 'get doll', 'here13'],
            ['Step in', 'look in closet'],
            ['Close it', 'close closet', undefined, 0]
          ]
        },
        {
          at: [115, 76, 11, 58],
          stand: [110, 128],
          near: 'f201',
          name: 'the closet',
          is: 'closet',
          look: [['Look in it', 'look in closet', undefined, 0]],
          hand: 'open closet'
        },
        {
          at: [23, 118, 16, 48],
          stand: [26, 141],
          name: 'the way back',
          is: 'door',
          look: 'look room',
          hand: [['Go back', 'look', undefined, 254]],
          talk: 'look room',
          zip: 'look room'
        },
        {
          at: [55, 98, 44, 37],
          stand: [70, 137],
          name: 'the bed',
          is: 'bed',
          hand: [['Sit down', 'sit on bed'], ['Look under it', 'look under bed']]
        },
        {at: [24, 45, 16, 55], name: 'the painting', is: 'painting', hand: 'look behind painting'},
        {at: [56, 60, 37, 45], name: 'the painting', is: 'painting', hand: 'look behind painting'},
        {at: [23, 15, 111, 152], name: 'the bedroom', is: 'room'}
      ],
      asks: [
        {
          when: 'f215',
          title: 'Geez, Larry. Do you have to?',
          list: [['Yes!', 'yes'], ['No, never mind', 'look room']]
        }
      ]
    }
  },
  items: {
    1: ['wallet', [['Look in it', 'look in wallet'], ['Count the money', 'count money']]],
    2: ['spray', [['Spray it', 'use spray'], ['Look at it', 'look spray']]],
    3: ['lint', [['Look at it', 'look lint'], ['Use it', 'use lint']]],
    4: ['watch', [['Look at it', 'look watch']]],
    5: ['apple', [['Eat it', 'eat apple'], ['Look at it', 'look apple']]],
    6: ['ring', [['Put it on', 'wear ring'], ['Look at it', 'look ring']]],
    7: ['whiskey', [['Drink it', 'drink whiskey'], ['Look at it', 'look whiskey']]],
    8: ['remote', [['Press the button', 'push button on remote'], ['Look at it', 'look remote']]],
    9: ['rose', [['Smell it', 'smell rose'], ['Look at it', 'look rose']]],
    10: [
      'rubber',
      [
        ['Put it on', 'wear rubber'],
        ['Take it off', 'remove rubber'],
        ['Look at it', 'look rubber']
      ]
    ],
    11: [
      'used rubber',
      [['Take it off', 'remove used rubber'], ['Look at it', 'look used rubber']]
    ],
    12: ['candy', [['Eat it', 'eat candy'], ['Look at it', 'look candy']]],
    13: [
      'doll',
      [
        ['Blow it up', 'inflate doll', '!f217'],
        ['Use it', 'use doll', 'f217'],
        ['Let the air out', 'deflate doll', 'f217'],
        ['Look at it', 'look doll']
      ]
    ],
    14: ['card', [['Look at it', 'look card']]],
    15: ['knife', [['Look at it', 'look knife'], ['Use it', 'use knife']]],
    16: ['wine', [['Drink it', 'drink wine'], ['Look at it', 'look wine']]],
    17: ['magazine', [['Open it', 'open magazine'], ['Look at it', 'look magazine']]],
    18: ['hammer', [['Look at it', 'look hammer'], ['Use it', 'use hammer']]],
    19: ['pills', [['Take one', 'eat pills'], ['Look at it', 'look pills']]],
    20: ['rope', [['Tie it to yourself', 'tie rope'], ['Look at it', 'look rope']]]
  },
  pictures: {
    views: {
      1: 101,
      2: 102,
      3: 103,
      4: 104,
      5: 105,
      6: 106,
      7: 107,
      8: 108,
      9: 109,
      10: 110,
      12: 112,
      13: 113,
      14: 114,
      15: 115,
      16: 116,
      17: 117,
      18: 118,
      19: 119,
      20: 120
    },
    drawn: {
      11: [
        '111111111111111111111111111111',
        '111111111111111111111111111111',
        '111111111111111111111111111111',
        '111111111111111111111111111111',
        '1117f17f1177f17111111111111111',
        '111788888888887111cccc11111111',
        '11177888888887711cddddc1111111',
        '111777777777777011cddc11111111',
        '1117777888877770111dd111111111',
        '111777877778777011dfdd11111111',
        '111778777777877011dfdd11111111',
        '111778777777877011dfddd1111111',
        '1117778777787770111dfddd111111',
        '11177778888777701111ddddd11111',
        '111777777777777011111ddddd1111',
        '1117777777777770111111dddd0111',
        '11110000000000001111111dd00111',
        '111111111111111111111111001111',
        '111111111111111111111111111111',
        '111111111111111111111111111111',
        '111111111111111111111111111111',
        '111111111111111111111111111111'
      ]
    }
  }
};
