// pages/api/listings.js

import dbConnect from '@/lib/db'
import Listing from '@/models/Listing'

// mirror your frontend categoryMap exactly
const categoryMap = {
  Goods: {
    'Electronics & Appliances': [
      'Smartphones & Tablets',
      'Computers & Laptops',
      'Televisions & Home Theater',
      'Kitchen Appliances',
      'Audio Equipment & Speakers',
    ],
    'Fashion & Apparel': [
      "Men’s Clothing",
      "Women’s Clothing",
      "Kids’ Clothing",
      'Footwear',
      'Accessories (Jewelry, Watches, Belts)',
    ],
    'Home & Living': [
      'Furniture (Indoor/Outdoor)',
      'Home Décor & Textiles',
      'Bedding & Bath',
      'Lighting & Lamps',
      'Kitchen & Dining',
    ],
    'Agro & Food': {
      'Fresh Produce': [],
      'Grains & Pulses': [],
      'Organic & Specialty Foods': [],
      'Farming Equipment & Tools': [],
      'Livestock & Animal Husbandry': [
        'Goats',
        'Cattle (Cows & Bulls)',
        'Sheep & Lambs',
        'Camels',
        'Poultry (Chickens, Ducks)',
      ],
    },
    'Automotive & Industrial': [
      'Vehicle Parts & Accessories',
      'Tyres & Wheels',
      'Oils & Fluids',
      'Power Tools',
      'Safety Equipment',
    ],
    'Health & Beauty': [
      'Skincare & Bodycare',
      'Makeup & Cosmetics',
      'Haircare & Styling',
      'Supplements & Vitamins',
      'Personal Hygiene',
    ],
    'Sports & Outdoors': [
      'Fitness Equipment',
      'Camping & Hiking Gear',
      'Bicycles & Accessories',
      'Water Sports Gear',
      'Team Sports Equipment',
    ],
    'Arts, Crafts & Hobbies': [
      'Art Supplies & Paints',
      'Musical Instruments',
      'Sewing & Knitting',
      'Collectibles & Memorabilia',
      'Model Kits & DIY Projects',
    ],
    'Books, Music & Media': [
      'Books & Textbooks',
      'Magazines & Comics',
      'Vinyl, CDs & DVDs',
      'Video Games & Consoles',
      'Digital Media (E-books, Software)',
    ],
    'Digital Goods': [
      'Software Licenses',
      'E-books & Digital Publications',
      'Templates & Graphics',
      'Online Courses & Tutorials',
      'Stock Photos & Videos',
    ],
  },
  Services: {
    'Home & Repair':               [],
    'Professional & Business':     [],
    'Events & Catering':           [],
    'Transportation & Logistics':  [],
    'IT & Digital Services':       [],
    'Education & Tutoring':        [],
    'Health & Wellness':           [],
    'Personal Care & Beauty':      [],
    'Financial & Legal':           [],
    'Recreation & Entertainment':  [],
  },
}

/**
 * Given a single stored `category` string, pull out all four levels.
 */
function splitCategoryPath(cat) {
  if (!cat) return { group: '', category: '', subcat: '', detail: '' }

  for (const [group, buckets] of Object.entries(categoryMap)) {
    for (const [lvl2, lvl2Val] of Object.entries(buckets)) {
      if (lvl2 === cat) {
        return { group, category: lvl2, subcat: '', detail: '' }
      }
      if (Array.isArray(lvl2Val) && lvl2Val.includes(cat)) {
        return { group, category: lvl2, subcat: cat, detail: '' }
      }
      if (typeof lvl2Val === 'object' && lvl2Val !== null) {
        for (const [lvl3, arr] of Object.entries(lvl2Val)) {
          if (lvl3 === cat) {
            return { group, category: lvl2, subcat: lvl3, detail: '' }
          }
          if (Array.isArray(arr) && arr.includes(cat)) {
            return { group, category: lvl2, subcat: lvl3, detail: cat }
          }
        }
      }
    }
  }

  return { group: '', category: '', subcat: '', detail: '' }
}

export default async function handler(req, res) {
  if (req.method !== 'GET') {
    res.setHeader('Allow', ['GET'])
    return res.status(405).end(`Method ${req.method} Not Allowed`)
  }

  // connect to database
  await dbConnect()

  // fetch approved listings only (case-insensitive)
  const listings = await Listing.find({
    status: { $regex: /^approved$/i }
  })
    .sort({ createdAt: -1 })
    .lean()

  // map each listing to include full 4-level category and corrected media fields
  const out = listings.map(l => {
    const derived = splitCategoryPath(l.category)

    return {
      _id:            l._id,
      title:          l.title,
      description:    l.description,

      price:          l.price    ?? 0,
      priceMin:       l.priceMin ?? l.price ?? 0,
      priceMax:       l.priceMax ?? l.price ?? 0,

      // expose video URL(s) correctly
      videoLink:      l.videoUrl            ?? l.externalVideoLink ?? '',
      videos:         Array.isArray(l.videos) ? l.videos : [],

      categoryGroup:  l.categoryGroup       ?? derived.group,
      category:       l.category            ?? derived.category,
      subcategory:    l.subcategory         || derived.subcat,
      subsubcategory: l.subsubcategory      || derived.detail,

      location: {
        county:       l.county       || l.location?.county       || '',
        constituency: l.constituency || l.location?.constituency || '',
        ward:         l.ward         || l.location?.ward         || '',
        town:         l.town         || l.location?.town         || ''
      },

      // ensure images field matches what your upload endpoint produces
      images:    Array.isArray(l.images) ? l.images : [],
      createdAt: l.createdAt,
      status:    l.status,
      tags:      l.tags      ?? [],
      reports:   l.reports   ?? []
    }
  })

  return res.status(200).json(out)
}
